/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family
Date:     21062026
**********************************************************************/
#include "stm32gxxx_tim1.h"

static tim1_par t1_par = { // Default
	.prescaler  = 119U,
	.autoreload = 19999U,
	.repetition = 0U
};

static void t1_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM1->PSC = prescaler;
    TIM1->ARR = autoreload;
    TIM1->RCR = t1_par.repetition;

    t1_par.prescaler  = prescaler;
    t1_par.autoreload = autoreload;

    SET_BIT(TIM1->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM1->BDTR, TIM_BDTR_MOE);
    SET_BIT(TIM1->EGR, TIM_EGR_UG);
    TIM1->SR = ~TIM_SR_UIF;

    (void)TIM1->SR; // Sync barrier
}

static void t1_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk2();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t1_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t1_init_freq(uint32_t target_freq_hz) {
	if (target_freq_hz == 0U) return;

	uint32_t tim_input_clk = dev()->get->timclk2();

	if (target_freq_hz > tim_input_clk) {
	    target_freq_hz = tim_input_clk;
	}

	uint32_t total_ticks = (tim_input_clk + (target_freq_hz / 2U)) / target_freq_hz;
	uint32_t psc = (total_ticks + 65535U) / 65536U;

	if (psc > 0U) {
	    psc -= 1U;
	}
	if (psc > 65535U) {
	    psc = 65535U;
	}

	uint32_t arr = (total_ticks / (psc + 1U));
	if (arr > 0U) {
	    arr -= 1U;
	}
	if (arr > 65535U) {
	    arr = 65535U;
	}

	t1_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t1_interrupt_u_en(void) {
    SET_BIT(TIM1->DIER, TIM_DIER_UIE);
}

static void t1_interrupt_u_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_UIE);
}

static void t1_interrupt_t_en(void) {
    SET_BIT(TIM1->DIER, TIM_DIER_TIE);
}

static void t1_interrupt_t_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_TIE);
}

static void t1_interrupt_cc1_en(void)
{
    SET_BIT(TIM1->DIER, TIM_DIER_CC1IE);
}

static void t1_interrupt_cc1_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_CC1IE);
}

static void t1_interrupt_cc2_en(void)
{
    SET_BIT(TIM1->DIER, TIM_DIER_CC2IE);
}

static void t1_interrupt_cc2_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_CC2IE);
}

static void t1_interrupt_cc3_en(void)
{
    SET_BIT(TIM1->DIER, TIM_DIER_CC3IE);
}

static void t1_interrupt_cc3_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_CC3IE);
}

static void t1_interrupt_cc4_en(void)
{
    SET_BIT(TIM1->DIER, TIM_DIER_CC4IE);
}

static void t1_interrupt_cc4_di(void) {
    CLEAR_BIT(TIM1->DIER, TIM_DIER_CC4IE);
}

static void t1_start(void) { 
    SET_BIT(TIM1->CR1, TIM_CR1_CEN);
}

static void t1_stop(void)  { 
    CLEAR_BIT(TIM1->CR1, TIM_CR1_CEN);
}

static void t1_set_pulse(tim1_ch_t ch, uint16_t pulse_width) {
    switch (ch) {
        case TIM1_CH1: TIM1->CCR1 = pulse_width; break;
        case TIM1_CH2: TIM1->CCR2 = pulse_width; break;
        case TIM1_CH3: TIM1->CCR3 = pulse_width; break;
        case TIM1_CH4: TIM1->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t1_config_pwm(tim1_ch_t ch, pwm_mode_t mode, uint16_t pulse_width) {
    if (ch > TIM1_CH4) return;

    CLEAR_BIT(TIM1->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM1_CH3) ? &TIM1->CCMR1 : &TIM1->CCMR2;
    uint32_t shift = (ch == TIM1_CH1 || ch == TIM1_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t1_set_pulse(ch, pulse_width);
    SET_BIT(TIM1->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t1_enable_complementary(tim1_ch_t ch, uint8_t enable_main, uint8_t enable_comp) {
    if (ch > TIM1_CH4) return;

    uint32_t target_bits = 0U;
    uint32_t clear_bits  = 0U;
    uint32_t shift       = (ch * 4U);

    if (enable_main) target_bits |= TIM_CCER_CC1E;  else clear_bits |= TIM_CCER_CC1E;
    if (enable_comp && (ch < TIM1_CH4)) target_bits |= TIM_CCER_CC1NE; else clear_bits |= TIM_CCER_CC1NE;

    CLEAR_BIT(TIM1->CCER, (clear_bits << shift));
    SET_BIT(TIM1->CCER, (target_bits << shift));
}

static void t1_config_deadtime(uint8_t deadtime_value) {
    MODIFY_REG(TIM1->BDTR, TIM_BDTR_DTG, (uint32_t)deadtime_value);
}

/* --- Input Capture Implementation --- */

static void t1_config_capture(tim1_ch_t ch, ic_edge_t edge) {
    if (ch > TIM1_CH4) return;

    CLEAR_BIT(TIM1->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM1_CH3) ? &TIM1->CCMR1 : &TIM1->CCMR2;
    uint32_t shift = (ch == TIM1_CH1 || ch == TIM1_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift); // CCxS = 01 (Direct input mapping)

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM1->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM1->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint16_t t1_get_capture(tim1_ch_t ch) {
    switch (ch) {
        case TIM1_CH1: return (uint16_t)TIM1->CCR1;
        case TIM1_CH2: return (uint16_t)TIM1->CCR2;
        case TIM1_CH3: return (uint16_t)TIM1->CCR3;
        case TIM1_CH4: return (uint16_t)TIM1->CCR4;
        default:       return 0U;
    }
}

static tim1_run t1_run = {
	.init_by_ticks        = t1_init_by_ticks,
	.init_by_freq         = t1_init_by_freq,
	.init_freq            = t1_init_freq,

	.interrupt_u_enable        = t1_interrupt_u_en,
	.interrupt_u_disable       = t1_interrupt_u_di,
	.interrupt_t_enable        = t1_interrupt_t_en,
	.interrupt_t_disable       = t1_interrupt_t_di,
	.interrupt_cc1_enable      = t1_interrupt_cc1_en,
	.interrupt_cc1_disable     = t1_interrupt_cc1_di,
	.interrupt_cc2_enable      = t1_interrupt_cc2_en,
	.interrupt_cc2_disable     = t1_interrupt_cc2_di,
	.interrupt_cc3_enable      = t1_interrupt_cc3_en,
	.interrupt_cc3_disable     = t1_interrupt_cc3_di,
	.interrupt_cc4_enable      = t1_interrupt_cc4_en,
	.interrupt_cc4_disable     = t1_interrupt_cc4_di,

	.start                = t1_start,
	.stop                 = t1_stop,
    .config_pwm           = t1_config_pwm,
	.enable_complementary = t1_enable_complementary,
	.config_deadtime      = t1_config_deadtime,
	.set_pulse            = t1_set_pulse,
	.config_capture       = t1_config_capture,
	.get_capture          = t1_get_capture
};

TIM1_Handle t1_instance = {
	.reg   = TIM1,
	.par = &t1_par,
	.run = &t1_run,
};

TIM1_Handle* tim1(void) {
    return &t1_instance;
}

/*** EOF ***/
