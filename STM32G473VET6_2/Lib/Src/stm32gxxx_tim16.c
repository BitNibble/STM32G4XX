/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim16.h"

static tim16_parameter t16_par = {
	.prescaler  = 119U,
	.autoreload = 19999U,
	.repetition = 0U
};

static void t16_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM16->PSC = prescaler;
    TIM16->ARR = autoreload;
    TIM16->RCR = t16_par.repetition;

    t16_par.prescaler  = prescaler;
    t16_par.autoreload = autoreload;

    SET_BIT(TIM16->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM16->BDTR, TIM_BDTR_MOE);
    SET_BIT(TIM16->EGR, TIM_EGR_UG);
    TIM16->SR = ~TIM_SR_UIF;

    (void)TIM16->SR;
}

static void t16_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk2();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t16_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t16_init_freq(uint32_t target_freq_hz) {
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

	t16_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t16_interrupt_u_en(void)   { SET_BIT(TIM16->DIER, TIM_DIER_UIE); }
static void t16_interrupt_u_di(void)   { CLEAR_BIT(TIM16->DIER, TIM_DIER_UIE); }
static void t16_interrupt_cc1_en(void) { SET_BIT(TIM16->DIER, TIM_DIER_CC1IE); }
static void t16_interrupt_cc1_di(void) { CLEAR_BIT(TIM16->DIER, TIM_DIER_CC1IE); }

static void t16_start(void) { SET_BIT(TIM16->CR1, TIM_CR1_CEN); }
static void t16_stop(void)  { CLEAR_BIT(TIM16->CR1, TIM_CR1_CEN); }

static void t16_set_pulse(tim16_ch_t ch, uint16_t pulse_width) {
    if (ch == TIM16_CH1) {
        TIM16->CCR1 = pulse_width;
    }
}

static void t16_config_pwm(tim16_ch_t ch, tim16_pwm_mode_t mode, uint16_t pulse_width) {
    if (ch != TIM16_CH1) return;

    CLEAR_BIT(TIM16->CCER, TIM_CCER_CC1E);

    uint32_t ccmr_mask = 0xFFU;
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U));

    MODIFY_REG(TIM16->CCMR1, ccmr_mask, ccmr_val);

    t16_set_pulse(ch, pulse_width);
    SET_BIT(TIM16->CCER, TIM_CCER_CC1E);
}

static void t16_enable_complementary(tim16_ch_t ch, uint8_t enable_main, uint8_t enable_comp) {
    if (ch != TIM16_CH1) return;

    uint32_t target_bits = 0U;
    uint32_t clear_bits  = 0U;

    if (enable_main) target_bits |= TIM_CCER_CC1E;  else clear_bits |= TIM_CCER_CC1E;
    if (enable_comp) target_bits |= TIM_CCER_CC1NE; else clear_bits |= TIM_CCER_CC1NE;

    CLEAR_BIT(TIM16->CCER, clear_bits);
    SET_BIT(TIM16->CCER, target_bits);
}

static void t16_config_deadtime(uint8_t deadtime_value) {
    MODIFY_REG(TIM16->BDTR, TIM_BDTR_DTG, (uint32_t)deadtime_value);
}

static void t16_config_capture(tim16_ch_t ch, tim16_ic_edge_t edge) {
    if (ch != TIM16_CH1) return;

    CLEAR_BIT(TIM16->CCER, TIM_CCER_CC1E);

    MODIFY_REG(TIM16->CCMR1, 0xFFU, 0x01U);

    uint32_t polarity_bits = 0U;
    if (edge == TIM16_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM16_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM16->CCER, (TIM_CCER_CC1P | TIM_CCER_CC1NP), polarity_bits);
    SET_BIT(TIM16->CCER, TIM_CCER_CC1E);
}

static uint16_t t16_get_capture(tim16_ch_t ch) {
    return (ch == TIM16_CH1) ? (uint16_t)TIM16->CCR1 : 0U;
}

static tim16_interrupt t16_int = {
		.u_enable   = t16_interrupt_u_en,
		.u_disable  = t16_interrupt_u_di,
		.cc1_enable = t16_interrupt_cc1_en,
		.cc1_disable= t16_interrupt_cc1_di,
};

static void t16_output_ch1_en(void)   { SET_BIT(TIM16->CCER, TIM_CCER_CC1E); }
static void t16_output_ch1_di(void)   { CLEAR_BIT(TIM16->CCER, TIM_CCER_CC1E); }
static void t16_output_ch1n_en(void)  { SET_BIT(TIM16->CCER, TIM_CCER_CC1NE); }
static void t16_output_ch1n_di(void)  { CLEAR_BIT(TIM16->CCER, TIM_CCER_CC1NE); }

static void t16_output_main_en(void)  { SET_BIT(TIM16->BDTR, TIM_BDTR_MOE); }
static void t16_output_main_di(void)  { CLEAR_BIT(TIM16->BDTR, TIM_BDTR_MOE); }

static tim16_output t16_out = {
	.ch1_enable   = t16_output_ch1_en,
	.ch1_disable  = t16_output_ch1_di,
	.ch1n_enable  = t16_output_ch1n_en,
	.ch1n_disable = t16_output_ch1n_di,
	.main_enable  = t16_output_main_en,
	.main_disable = t16_output_main_di,
};

static tim16_run t16_run = {
	.init_by_ticks        = t16_init_by_ticks,
	.init_by_freq         = t16_init_by_freq,
	.init_freq            = t16_init_freq,

	.start                = t16_start,
	.stop                 = t16_stop,

	.config_pwm           = t16_config_pwm,
	.enable_complementary = t16_enable_complementary,
	.config_deadtime      = t16_config_deadtime,
	.set_pulse            = t16_set_pulse,
	.config_capture       = t16_config_capture,
	.get_capture          = t16_get_capture
};

static TIM16_Handle t16_instance = {
	.reg = TIM16,
	.par = &t16_par,
	.flag = &t16_int,
	.output = &t16_out,
	.run = &t16_run,
};

TIM16_Handle* tim16(void) {
    return &t16_instance;
}
/*** EOF ***/
