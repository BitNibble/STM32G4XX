/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim3.h"

static tim3_parameter t3_par = {
	.prescaler  = 119U,
	.autoreload = 19999U
};

static void t3_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM3->PSC = prescaler;
    TIM3->ARR = autoreload;

    t3_par.prescaler  = prescaler;
    t3_par.autoreload = autoreload;

    SET_BIT(TIM3->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM3->EGR, TIM_EGR_UG);
    TIM3->SR = ~TIM_SR_UIF;

    (void)TIM3->SR;
}

static void t3_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk1();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t3_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t3_init_freq(uint32_t target_freq_hz) {
	if (target_freq_hz == 0U) return;

	uint32_t tim_input_clk = dev()->get->timclk1();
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

	t3_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t3_interrupt_u_en(void)   { SET_BIT(TIM3->DIER, TIM_DIER_UIE); }
static void t3_interrupt_u_di(void)   { CLEAR_BIT(TIM3->DIER, TIM_DIER_UIE); }
static void t3_interrupt_t_en(void)   { SET_BIT(TIM3->DIER, TIM_DIER_TIE); }
static void t3_interrupt_t_di(void)   { CLEAR_BIT(TIM3->DIER, TIM_DIER_TIE); }
static void t3_interrupt_cc1_en(void) { SET_BIT(TIM3->DIER, TIM_DIER_CC1IE); }
static void t3_interrupt_cc1_di(void) { CLEAR_BIT(TIM3->DIER, TIM_DIER_CC1IE); }
static void t3_interrupt_cc2_en(void) { SET_BIT(TIM3->DIER, TIM_DIER_CC2IE); }
static void t3_interrupt_cc2_di(void) { CLEAR_BIT(TIM3->DIER, TIM_DIER_CC2IE); }
static void t3_interrupt_cc3_en(void) { SET_BIT(TIM3->DIER, TIM_DIER_CC3IE); }
static void t3_interrupt_cc3_di(void) { CLEAR_BIT(TIM3->DIER, TIM_DIER_CC3IE); }
static void t3_interrupt_cc4_en(void) { SET_BIT(TIM3->DIER, TIM_DIER_CC4IE); }
static void t3_interrupt_cc4_di(void) { CLEAR_BIT(TIM3->DIER, TIM_DIER_CC4IE); }

static void t3_start(void) { SET_BIT(TIM3->CR1, TIM_CR1_CEN); }
static void t3_stop(void)  { CLEAR_BIT(TIM3->CR1, TIM_CR1_CEN); }

static void t3_set_pulse(tim3_ch_t ch, uint16_t pulse_width) {
    switch (ch) {
        case TIM3_CH1: TIM3->CCR1 = pulse_width; break;
        case TIM3_CH2: TIM3->CCR2 = pulse_width; break;
        case TIM3_CH3: TIM3->CCR3 = pulse_width; break;
        case TIM3_CH4: TIM3->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t3_config_pwm(tim3_ch_t ch, tim3_pwm_mode_t mode, uint16_t pulse_width) {
    if (ch > TIM3_CH4) return;

    CLEAR_BIT(TIM3->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM3_CH3) ? &TIM3->CCMR1 : &TIM3->CCMR2;
    uint32_t shift = (ch == TIM3_CH1 || ch == TIM3_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t3_set_pulse(ch, pulse_width);
    SET_BIT(TIM3->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t3_config_capture(tim3_ch_t ch, tim3_ic_edge_t edge) {
    if (ch > TIM3_CH4) return;

    CLEAR_BIT(TIM3->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM3_CH3) ? &TIM3->CCMR1 : &TIM3->CCMR2;
    uint32_t shift = (ch == TIM3_CH1 || ch == TIM3_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM3_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM3_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM3->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM3->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint16_t t3_get_capture(tim3_ch_t ch) {
    switch (ch) {
        case TIM3_CH1: return (uint16_t)TIM3->CCR1;
        case TIM3_CH2: return (uint16_t)TIM3->CCR2;
        case TIM3_CH3: return (uint16_t)TIM3->CCR3;
        case TIM3_CH4: return (uint16_t)TIM3->CCR4;
        default:         return 0U;
    }
}

static tim3_interrupt t3_int = {
	.u_enable   = t3_interrupt_u_en,
	.u_disable  = t3_interrupt_u_di,
	.t_enable   = t3_interrupt_t_en,
	.t_disable  = t3_interrupt_t_di,
	.cc1_enable = t3_interrupt_cc1_en,
	.cc1_disable= t3_interrupt_cc1_di,
	.cc2_enable = t3_interrupt_cc2_en,
	.cc2_disable= t3_interrupt_cc2_di,
	.cc3_enable = t3_interrupt_cc3_en,
	.cc3_disable= t3_interrupt_cc3_di,
	.cc4_enable = t3_interrupt_cc4_en,
	.cc4_disable= t3_interrupt_cc4_di,
};

static void t3_output_ch1_en(void) { SET_BIT(TIM3->CCER, TIM_CCER_CC1E); }
static void t3_output_ch1_di(void) { CLEAR_BIT(TIM3->CCER, TIM_CCER_CC1E); }
static void t3_output_ch2_en(void) { SET_BIT(TIM3->CCER, TIM_CCER_CC2E); }
static void t3_output_ch2_di(void) { CLEAR_BIT(TIM3->CCER, TIM_CCER_CC2E); }
static void t3_output_ch3_en(void) { SET_BIT(TIM3->CCER, TIM_CCER_CC3E); }
static void t3_output_ch3_di(void) { CLEAR_BIT(TIM3->CCER, TIM_CCER_CC3E); }
static void t3_output_ch4_en(void) { SET_BIT(TIM3->CCER, TIM_CCER_CC4E); }
static void t3_output_ch4_di(void) { CLEAR_BIT(TIM3->CCER, TIM_CCER_CC4E); }

static tim3_output t3_out = {
	.ch1_enable  = t3_output_ch1_en,
	.ch1_disable = t3_output_ch1_di,
	.ch2_enable  = t3_output_ch2_en,
	.ch2_disable = t3_output_ch2_di,
	.ch3_enable  = t3_output_ch3_en,
	.ch3_disable = t3_output_ch3_di,
	.ch4_enable  = t3_output_ch4_en,
	.ch4_disable = t3_output_ch4_di,
};

static tim3_run t3_run = {
	.init_by_ticks        = t3_init_by_ticks,
	.init_by_freq         = t3_init_by_freq,
	.init_freq            = t3_init_freq,

	.start                = t3_start,
	.stop                 = t3_stop,

	.config_pwm           = t3_config_pwm,
	.set_pulse            = t3_set_pulse,
	.config_capture       = t3_config_capture,
	.get_capture          = t3_get_capture
};

static TIM3_Handle t3_instance = {
	.reg = TIM3,
	.par = &t3_par,
	.flag = &t3_int,
	.output = &t3_out,
	.run = &t3_run,
};

TIM3_Handle* tim3(void) {
    return &t3_instance;
}
/*** EOF ***/
