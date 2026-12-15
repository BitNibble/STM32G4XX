/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim2.h"

static tim2_parameter t2_par = {
	.prescaler  = 119U,
	.autoreload = 19999U
};

static void t2_init_by_ticks(uint16_t prescaler, uint32_t autoreload) {
    TIM2->PSC = prescaler;
    TIM2->ARR = autoreload;

    t2_par.prescaler  = prescaler;
    t2_par.autoreload = autoreload;

    SET_BIT(TIM2->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM2->EGR, TIM_EGR_UG);
    TIM2->SR = ~TIM_SR_UIF;

    (void)TIM2->SR;
}

static void t2_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk1();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 0xFFFFFFFFU) {
        calculated_arr = 0xFFFFFFFFU;
    }

    t2_init_by_ticks(prescaler, (uint32_t)calculated_arr);
}

static void t2_init_freq(uint32_t target_freq_hz) {
	if (target_freq_hz == 0U) return;

	uint32_t tim_input_clk = dev()->get->timclk1();
	if (target_freq_hz > tim_input_clk) {
	    target_freq_hz = tim_input_clk;
	}

	uint32_t total_ticks = (tim_input_clk + (target_freq_hz / 2U)) / target_freq_hz;
	uint32_t psc = 0U;
	uint32_t arr = (total_ticks > 0U) ? (total_ticks - 1U) : 0U;

	t2_init_by_ticks((uint16_t)psc, arr);
}

static void t2_interrupt_u_en(void)   { SET_BIT(TIM2->DIER, TIM_DIER_UIE); }
static void t2_interrupt_u_di(void)   { CLEAR_BIT(TIM2->DIER, TIM_DIER_UIE); }
static void t2_interrupt_t_en(void)   { SET_BIT(TIM2->DIER, TIM_DIER_TIE); }
static void t2_interrupt_t_di(void)   { CLEAR_BIT(TIM2->DIER, TIM_DIER_TIE); }
static void t2_interrupt_cc1_en(void) { SET_BIT(TIM2->DIER, TIM_DIER_CC1IE); }
static void t2_interrupt_cc1_di(void) { CLEAR_BIT(TIM2->DIER, TIM_DIER_CC1IE); }
static void t2_interrupt_cc2_en(void) { SET_BIT(TIM2->DIER, TIM_DIER_CC2IE); }
static void t2_interrupt_cc2_di(void) { CLEAR_BIT(TIM2->DIER, TIM_DIER_CC2IE); }
static void t2_interrupt_cc3_en(void) { SET_BIT(TIM2->DIER, TIM_DIER_CC3IE); }
static void t2_interrupt_cc3_di(void) { CLEAR_BIT(TIM2->DIER, TIM_DIER_CC3IE); }
static void t2_interrupt_cc4_en(void) { SET_BIT(TIM2->DIER, TIM_DIER_CC4IE); }
static void t2_interrupt_cc4_di(void) { CLEAR_BIT(TIM2->DIER, TIM_DIER_CC4IE); }

static void t2_start(void) { SET_BIT(TIM2->CR1, TIM_CR1_CEN); }
static void t2_stop(void)  { CLEAR_BIT(TIM2->CR1, TIM_CR1_CEN); }

static void t2_set_pulse(tim2_ch_t ch, uint32_t pulse_width) {
    switch (ch) {
        case TIM2_CH1: TIM2->CCR1 = pulse_width; break;
        case TIM2_CH2: TIM2->CCR2 = pulse_width; break;
        case TIM2_CH3: TIM2->CCR3 = pulse_width; break;
        case TIM2_CH4: TIM2->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t2_config_pwm(tim2_ch_t ch, tim2_pwm_mode_t mode, uint32_t pulse_width) {
    if (ch > TIM2_CH4) return;

    CLEAR_BIT(TIM2->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM2_CH3) ? &TIM2->CCMR1 : &TIM2->CCMR2;
    uint32_t shift = (ch == TIM2_CH1 || ch == TIM2_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t2_set_pulse(ch, pulse_width);
    SET_BIT(TIM2->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t2_config_capture(tim2_ch_t ch, tim2_ic_edge_t edge) {
    if (ch > TIM2_CH4) return;

    CLEAR_BIT(TIM2->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM2_CH3) ? &TIM2->CCMR1 : &TIM2->CCMR2;
    uint32_t shift = (ch == TIM2_CH1 || ch == TIM2_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM2_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM2_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM2->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM2->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint32_t t2_get_capture(tim2_ch_t ch) {
    switch (ch) {
        case TIM2_CH1: return (uint32_t)TIM2->CCR1;
        case TIM2_CH2: return (uint32_t)TIM2->CCR2;
        case TIM2_CH3: return (uint32_t)TIM2->CCR3;
        case TIM2_CH4: return (uint32_t)TIM2->CCR4;
        default:         return 0U;
    }
}

static tim2_interrupt t2_int = {
	.u_enable   = t2_interrupt_u_en,
	.u_disable  = t2_interrupt_u_di,
	.t_enable   = t2_interrupt_t_en,
	.t_disable  = t2_interrupt_t_di,
	.cc1_enable = t2_interrupt_cc1_en,
	.cc1_disable= t2_interrupt_cc1_di,
	.cc2_enable = t2_interrupt_cc2_en,
	.cc2_disable= t2_interrupt_cc2_di,
	.cc3_enable = t2_interrupt_cc3_en,
	.cc3_disable= t2_interrupt_cc3_di,
	.cc4_enable = t2_interrupt_cc4_en,
	.cc4_disable= t2_interrupt_cc4_di,
};

static void t2_output_ch1_en(void) { SET_BIT(TIM2->CCER, TIM_CCER_CC1E); }
static void t2_output_ch1_di(void) { CLEAR_BIT(TIM2->CCER, TIM_CCER_CC1E); }
static void t2_output_ch2_en(void) { SET_BIT(TIM2->CCER, TIM_CCER_CC2E); }
static void t2_output_ch2_di(void) { CLEAR_BIT(TIM2->CCER, TIM_CCER_CC2E); }
static void t2_output_ch3_en(void) { SET_BIT(TIM2->CCER, TIM_CCER_CC3E); }
static void t2_output_ch3_di(void) { CLEAR_BIT(TIM2->CCER, TIM_CCER_CC3E); }
static void t2_output_ch4_en(void) { SET_BIT(TIM2->CCER, TIM_CCER_CC4E); }
static void t2_output_ch4_di(void) { CLEAR_BIT(TIM2->CCER, TIM_CCER_CC4E); }

static tim2_output t2_out = {
	.ch1_enable  = t2_output_ch1_en,
	.ch1_disable = t2_output_ch1_di,
	.ch2_enable  = t2_output_ch2_en,
	.ch2_disable = t2_output_ch2_di,
	.ch3_enable  = t2_output_ch3_en,
	.ch3_disable = t2_output_ch3_di,
	.ch4_enable  = t2_output_ch4_en,
	.ch4_disable = t2_output_ch4_di,
};

static tim2_run t2_run = {
	.init_by_ticks        = t2_init_by_ticks,
	.init_by_freq         = t2_init_by_freq,
	.init_freq            = t2_init_freq,

	.start                = t2_start,
	.stop                 = t2_stop,

	.config_pwm           = t2_config_pwm,
	.set_pulse            = t2_set_pulse,
	.config_capture       = t2_config_capture,
	.get_capture          = t2_get_capture
};

static TIM2_Handle t2_instance = {
	.reg = TIM2,
	.par = &t2_par,
	.flag = &t2_int,
	.output = &t2_out,
	.run = &t2_run,
};

TIM2_Handle* tim2(void) {
    return &t2_instance;
}
/*** EOF ***/
