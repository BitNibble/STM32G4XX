/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim8.h"

static tim8_par t8_par = {
	.prescaler  = 119U,
	.autoreload = 19999U,
	.repetition = 0U
};

static void t8_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM8->PSC = prescaler;
    TIM8->ARR = autoreload;
    TIM8->RCR = t8_par.repetition;

    t8_par.prescaler  = prescaler;
    t8_par.autoreload = autoreload;

    SET_BIT(TIM8->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM8->BDTR, TIM_BDTR_MOE);
    SET_BIT(TIM8->EGR, TIM_EGR_UG);
    TIM8->SR = ~TIM_SR_UIF;

    (void)TIM8->SR;
}

static void t8_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk2();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t8_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t8_init_freq(uint32_t target_freq_hz) {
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

	t8_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t8_interrupt_u_en(void)   { SET_BIT(TIM8->DIER, TIM_DIER_UIE); }
static void t8_interrupt_u_di(void)   { CLEAR_BIT(TIM8->DIER, TIM_DIER_UIE); }
static void t8_interrupt_t_en(void)   { SET_BIT(TIM8->DIER, TIM_DIER_TIE); }
static void t8_interrupt_t_di(void)   { CLEAR_BIT(TIM8->DIER, TIM_DIER_TIE); }
static void t8_interrupt_cc1_en(void) { SET_BIT(TIM8->DIER, TIM_DIER_CC1IE); }
static void t8_interrupt_cc1_di(void) { CLEAR_BIT(TIM8->DIER, TIM_DIER_CC1IE); }
static void t8_interrupt_cc2_en(void) { SET_BIT(TIM8->DIER, TIM_DIER_CC2IE); }
static void t8_interrupt_cc2_di(void) { CLEAR_BIT(TIM8->DIER, TIM_DIER_CC2IE); }
static void t8_interrupt_cc3_en(void) { SET_BIT(TIM8->DIER, TIM_DIER_CC3IE); }
static void t8_interrupt_cc3_di(void) { CLEAR_BIT(TIM8->DIER, TIM_DIER_CC3IE); }
static void t8_interrupt_cc4_en(void) { SET_BIT(TIM8->DIER, TIM_DIER_CC4IE); }
static void t8_interrupt_cc4_di(void) { CLEAR_BIT(TIM8->DIER, TIM_DIER_CC4IE); }

static void t8_start(void) { SET_BIT(TIM8->CR1, TIM_CR1_CEN); }
static void t8_stop(void)  { CLEAR_BIT(TIM8->CR1, TIM_CR1_CEN); }

static void t8_set_pulse(tim8_ch_t ch, uint16_t pulse_width) {
    switch (ch) {
        case TIM8_CH1: TIM8->CCR1 = pulse_width; break;
        case TIM8_CH2: TIM8->CCR2 = pulse_width; break;
        case TIM8_CH3: TIM8->CCR3 = pulse_width; break;
        case TIM8_CH4: TIM8->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t8_config_pwm(tim8_ch_t ch, tim8_pwm_mode_t mode, uint16_t pulse_width) {
    if (ch > TIM8_CH4) return;

    CLEAR_BIT(TIM8->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM8_CH3) ? &TIM8->CCMR1 : &TIM8->CCMR2;
    uint32_t shift = (ch == TIM8_CH1 || ch == TIM8_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t8_set_pulse(ch, pulse_width);
    SET_BIT(TIM8->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t8_enable_complementary(tim8_ch_t ch, uint8_t enable_main, uint8_t enable_comp) {
    if (ch > TIM8_CH4) return;

    uint32_t target_bits = 0U;
    uint32_t clear_bits  = 0U;
    uint32_t shift       = (ch * 4U);

    if (enable_main) target_bits |= TIM_CCER_CC1E;  else clear_bits |= TIM_CCER_CC1E;
    if (enable_comp && (ch < TIM8_CH4)) target_bits |= TIM_CCER_CC1NE; else clear_bits |= TIM_CCER_CC1NE;

    CLEAR_BIT(TIM8->CCER, (clear_bits << shift));
    SET_BIT(TIM8->CCER, (target_bits << shift));
}

static void t8_config_deadtime(uint8_t deadtime_value) {
    MODIFY_REG(TIM8->BDTR, TIM_BDTR_DTG, (uint32_t)deadtime_value);
}

static void t8_config_capture(tim8_ch_t ch, tim8_ic_edge_t edge) {
    if (ch > TIM8_CH4) return;

    CLEAR_BIT(TIM8->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM8_CH3) ? &TIM8->CCMR1 : &TIM8->CCMR2;
    uint32_t shift = (ch == TIM8_CH1 || ch == TIM8_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM8_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM8_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM8->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM8->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint16_t t8_get_capture(tim8_ch_t ch) {
    switch (ch) {
        case TIM8_CH1: return (uint16_t)TIM8->CCR1;
        case TIM8_CH2: return (uint16_t)TIM8->CCR2;
        case TIM8_CH3: return (uint16_t)TIM8->CCR3;
        case TIM8_CH4: return (uint16_t)TIM8->CCR4;
        default:         return 0U;
    }
}

static tim8_run t8_run = {
	.init_by_ticks        = t8_init_by_ticks,
	.init_by_freq         = t8_init_by_freq,
	.init_freq            = t8_init_freq,
	.interrupt_u_enable   = t8_interrupt_u_en,
	.interrupt_u_disable  = t8_interrupt_u_di,
	.interrupt_t_enable   = t8_interrupt_t_en,
	.interrupt_t_disable  = t8_interrupt_t_di,
	.interrupt_cc1_enable = t8_interrupt_cc1_en,
	.interrupt_cc1_disable= t8_interrupt_cc1_di,
	.interrupt_cc2_enable = t8_interrupt_cc2_en,
	.interrupt_cc2_disable= t8_interrupt_cc2_di,
	.interrupt_cc3_enable = t8_interrupt_cc3_en,
	.interrupt_cc3_disable= t8_interrupt_cc3_di,
	.interrupt_cc4_enable = t8_interrupt_cc4_en,
	.interrupt_cc4_disable= t8_interrupt_cc4_di,
	.start                = t8_start,
	.stop                 = t8_stop,
	.config_pwm           = t8_config_pwm,
	.enable_complementary = t8_enable_complementary,
	.config_deadtime      = t8_config_deadtime,
	.set_pulse            = t8_set_pulse,
	.config_capture       = t8_config_capture,
	.get_capture          = t8_get_capture
};

static TIM8_Handle t8_instance = {
	.reg = TIM8,
	.par = &t8_par,
	.run = &t8_run,
};

TIM8_Handle* tim8(void) {
    return &t8_instance;
}
/*** EOF ***/
