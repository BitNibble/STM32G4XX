#include "ws2812_dma.h"
#include "stm32g4xx.h"

// Timing calculations for 800kHz (1.25us period)
#define T_PERIOD  ((WS2812_SYSCLK_HZ / 800000UL) - 1)          // 212 at 170MHz
#define T_ONE     ((WS2812_SYSCLK_HZ * 800ULL) / 1000000000ULL) // ~136 ticks (800ns)
#define T_ZERO    ((WS2812_SYSCLK_HZ * 400ULL) / 1000000000ULL) // ~68 ticks  (400ns)

#define BITS_PER_LED   24
#define RESET_SLOTS    50 // 50 * 1.25us = 62.5us LOW latch pulse
#define DMA_BUF_LEN    ((WS2812_NUM_LEDS * BITS_PER_LED) + RESET_SLOTS)

// DMAMUX Request ID 46 = TIM1_UP on STM32G4xx
#define DMAMUX_REQ_TIM1_UP  46U

// Public logical RGB vector
ws2812_rgb_t ws2812_leds[WS2812_NUM_LEDS];

// Internal 16-bit PWM buffer for DMA -> TIM1->CCR1
static uint16_t pwm_buffer[DMA_BUF_LEN];
static volatile bool busy = false;

static void serialize_leds_to_pwm(void) {
    uint16_t *ptr = pwm_buffer;

    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) {
        // Pack into GRB order (MSB first) as required by WS2812
        uint32_t grb = ((uint32_t)ws2812_leds[i].g << 16) |
                       ((uint32_t)ws2812_leds[i].r << 8)  |
                       ((uint32_t)ws2812_leds[i].b);

        for (int8_t bit = 23; bit >= 0; bit--) {
            *ptr++ = (grb & (1UL << bit)) ? T_ONE : T_ZERO;
        }
    }
}

void ws2812_init(void) {
    // 1. Enable peripheral clocks: GPIOA, TIM1, DMA1, DMAMUX1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN | RCC_AHB1ENR_DMAMUX1EN;

    // 2. Configure PA8 as Alternate Function AF6 (TIM1_CH1), Very High Speed
    GPIOA->MODER   &= ~GPIO_MODER_MODE8_Msk;
    GPIOA->MODER   |=  (2U << GPIO_MODER_MODE8_Pos);
    GPIOA->OSPEEDR |=  (3U << GPIO_OSPEEDR_OSPEED8_Pos);
    GPIOA->AFR[1]  &= ~GPIO_AFRH_AFSEL8_Msk;
    GPIOA->AFR[1]  |=  (6U << GPIO_AFRH_AFSEL8_Pos); // AF6 = TIM1_CH1

    // 3. Configure TIM1 Time Base & PWM Mode 1 (Preload enabled)
    TIM1->CR1   = 0;
    TIM1->PSC   = 0;
    TIM1->ARR   = T_PERIOD;
    TIM1->CCR1  = 0;
    TIM1->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE; // PWM1 + Preload
    TIM1->CCER  = TIM_CCER_CC1E;                                // Enable CH1 output
    TIM1->BDTR |= TIM_BDTR_MOE;                                 // Main Output Enable
    TIM1->CR1  |= TIM_CR1_ARPE;

    // Enable DMA request on Timer Update (every 1.25us period boundary)
    TIM1->DIER |= TIM_DIER_UDE;

    // 4. Route TIM1_UP request to DMA1 Channel 1 via DMAMUX1 Channel 0
    DMAMUX1_Channel0->CCR = (DMAMUX_REQ_TIM1_UP & DMAMUX_CxCR_DMAREQ_ID_Msk);

    // 5. Configure DMA1 Channel 1 (Memory -> Peripheral, 16-bit, Memory Increment)
    DMA1_Channel1->CCR  = 0;
    DMA1_Channel1->CPAR = (uint32_t)&(TIM1->CCR1);
    DMA1_Channel1->CCR  = (1U << DMA_CCR_MSIZE_Pos) | // 16-bit memory
                          (1U << DMA_CCR_PSIZE_Pos) | // 16-bit peripheral (CCR1)
                          DMA_CCR_MINC              | // Increment memory address
                          DMA_CCR_DIR               | // Read from memory, write to peripheral
                          (3U << DMA_CCR_PL_Pos)    | // Very High DMA priority
                          DMA_CCR_TCIE;               // Transfer Complete Interrupt Enable

    // 6. Enable DMA1 Channel 1 Interrupt in NVIC
    NVIC_SetPriority(DMA1_Channel1_IRQn, 2);
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    // Zero out trailing reset slots once (they never change)
    for (uint16_t i = (WS2812_NUM_LEDS * BITS_PER_LED); i < DMA_BUF_LEN; i++) {
        pwm_buffer[i] = 0;
    }

    ws2812_clear();
}

void ws2812_set_pixel(uint16_t index, ws2812_rgb_t color) {
    if (index >= WS2812_NUM_LEDS) return;
    ws2812_leds[index] = color;
}

void ws2812_fill(ws2812_rgb_t color) {
    for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) {
        ws2812_leds[i] = color;
    }
}

void ws2812_clear(void) {
    ws2812_fill((ws2812_rgb_t){0, 0, 0});
}

bool ws2812_is_busy(void) {
    return busy;
}

void ws2812_show(void) {
    if (busy) return;
    busy = true;

    serialize_leds_to_pwm();

    // 1. Disable DMA and clear flags
    DMA1_Channel1->CCR &= ~DMA_CCR_EN;
    DMA1->IFCR = DMA_IFCR_CGIF1;

    // 2. Start with a 1-cycle LOW dummy pulse (CCR1 = 0) so DMA feeds cleanly from index [0]
    TIM1->CCR1 = 0;
    TIM1->CNT  = 0;
    TIM1->EGR  = TIM_EGR_UG;
    TIM1->SR   = 0;

    // 3. Aim DMA directly at the start of pwm_buffer[0]
    DMA1_Channel1->CMAR  = (uint32_t)pwm_buffer;
    DMA1_Channel1->CNDTR = DMA_BUF_LEN;

    // 4. Enable DMA first, then start Timer1
    DMA1_Channel1->CCR |= DMA_CCR_EN;
    TIM1->CR1          |= TIM_CR1_CEN;
}

// Fires ONCE when the entire frame + reset latch finishes transferring
void DMA1_Channel1_IRQHandler(void) {
    if (DMA1->ISR & DMA_ISR_TCIF1) {
        DMA1->IFCR = DMA_IFCR_CTCIF1;

        TIM1->CR1          &= ~TIM_CR1_CEN;
        DMA1_Channel1->CCR &= ~DMA_CCR_EN;
        TIM1->CCR1          = 0;

        busy = false;
    }
}

