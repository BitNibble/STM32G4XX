/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim15.h"

static tim15_parameter t15_par = {
	.prescaler  = 119U,
	.autoreload = 19999U,
	.repetition = 0U
};

static void t15_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM15->PSC = prescaler;
    TIM15->ARR = autoreload;
    TIM15->RCR = t15_par.repetition;

    t15_par.prescaler  = prescaler;
    t15_par.autoreload = autoreload;

    SET_BIT(TIM15->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM15->BDTR, TIM_BDTR_MOE);
    SET_BIT(TIM15->EGR, TIM_EGR_UG);
    TIM15->SR = ~TIM_SR_UIF;

    (void)TIM15->SR;
}

static void t15_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk2();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t15_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t15_init_freq(uint32_t target_freq_hz) {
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

	t15_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t15_interrupt_u_en(void)   { SET_BIT(TIM15->DIER, TIM_DIER_UIE); }
static void t15_interrupt_u_di(void)   { CLEAR_BIT(TIM15->DIER, TIM_DIER_UIE); }
static void t15_interrupt_t_en(void)   { SET_BIT(TIM15->DIER, TIM_DIER_TIE); }
static void t15_interrupt_t_di(void)   { CLEAR_BIT(TIM15->DIER, TIM_DIER_TIE); }
static void t15_interrupt_cc1_en(void) { SET_BIT(TIM15->DIER, TIM_DIER_CC1IE); }
static void t15_interrupt_cc1_di(void) { CLEAR_BIT(TIM15->DIER, TIM_DIER_CC1IE); }
static void t15_interrupt_cc2_en(void) { SET_BIT(TIM15->DIER, TIM_DIER_CC2IE); }
static void t15_interrupt_cc2_di(void) { CLEAR_BIT(TIM15->DIER, TIM_DIER_CC2IE); }

static void t15_start(void) { SET_BIT(TIM15->CR1, TIM_CR1_CEN); }
static void t15_stop(void)  { CLEAR_BIT(TIM15->CR1, TIM_CR1_CEN); }

static void t15_set_pulse(tim15_ch_t ch, uint16_t pulse_width) {
    switch (ch) {
        case TIM15_CH1: TIM15->CCR1 = pulse_width; break;
        case TIM15_CH2: TIM15->CCR2 = pulse_width; break;
        default: break;
    }
}

static void t15_config_pwm(tim15_ch_t ch, tim15_pwm_mode_t mode, uint16_t pulse_width) {
    if (ch > TIM15_CH2) return;

    CLEAR_BIT(TIM15->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    uint32_t shift = (ch == TIM15_CH1) ? 0U : 8U;
    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(TIM15->CCMR1, ccmr_mask, ccmr_val);

    t15_set_pulse(ch, pulse_width);
    SET_BIT(TIM15->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t15_enable_complementary(tim15_ch_t ch, uint8_t enable_main, uint8_t enable_comp) {
    if (ch > TIM15_CH2) return;

    uint32_t target_bits = 0U;
    uint32_t clear_bits  = 0U;
    uint32_t shift       = (ch * 4U);

    if (enable_main) target_bits |= TIM_CCER_CC1E; else clear_bits |= TIM_CCER_CC1E;
    /* Only CH1 has complementary output CH1N on TIM15 */
    if (enable_comp && (ch == TIM15_CH1)) target_bits |= TIM_CCER_CC1NE; else clear_bits |= TIM_CCER_CC1NE;

    CLEAR_BIT(TIM15->CCER, (clear_bits << shift));
    SET_BIT(TIM15->CCER, (target_bits << shift));
}

static void t15_config_deadtime(uint8_t deadtime_value) {
    MODIFY_REG(TIM15->BDTR, TIM_BDTR_DTG, (uint32_t)deadtime_value);
}

static void t15_config_capture(tim15_ch_t ch, tim15_ic_edge_t edge) {
    if (ch > TIM15_CH2) return;

    CLEAR_BIT(TIM15->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    uint32_t shift = (ch == TIM15_CH1) ? 0U : 8U;
    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(TIM15->CCMR1, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM15_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM15_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM15->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM15->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint16_t t15_get_capture(tim15_ch_t ch) {
    switch (ch) {
        case TIM15_CH1: return (uint16_t)TIM15->CCR1;
        case TIM15_CH2: return (uint16_t)TIM15->CCR2;
        default:        return 0U;
    }
}

static tim15_interrupt t15_int = {
	.u_enable   = t15_interrupt_u_en,
	.u_disable  = t15_interrupt_u_di,
	.t_enable   = t15_interrupt_t_en,
	.t_disable  = t15_interrupt_t_di,
	.cc1_enable = t15_interrupt_cc1_en,
	.cc1_disable= t15_interrupt_cc1_di,
	.cc2_enable = t15_interrupt_cc2_en,
	.cc2_disable= t15_interrupt_cc2_di,
};

static void t15_output_ch1_en(void)   { SET_BIT(TIM15->CCER, TIM_CCER_CC1E); }
static void t15_output_ch1_di(void)   { CLEAR_BIT(TIM15->CCER, TIM_CCER_CC1E); }
static void t15_output_ch1n_en(void)  { SET_BIT(TIM15->CCER, TIM_CCER_CC1NE); }
static void t15_output_ch1n_di(void)  { CLEAR_BIT(TIM15->CCER, TIM_CCER_CC1NE); }

static void t15_output_ch2_en(void)   { SET_BIT(TIM15->CCER, TIM_CCER_CC2E); }
static void t15_output_ch2_di(void)   { CLEAR_BIT(TIM15->CCER, TIM_CCER_CC2E); }

static void t15_output_main_en(void)  { SET_BIT(TIM15->BDTR, TIM_BDTR_MOE); }
static void t15_output_main_di(void)  { CLEAR_BIT(TIM15->BDTR, TIM_BDTR_MOE); }

static tim15_output t15_out = {
	.ch1_enable   = t15_output_ch1_en,
	.ch1_disable  = t15_output_ch1_di,
	.ch1n_enable  = t15_output_ch1n_en,
	.ch1n_disable = t15_output_ch1n_di,
	.ch2_enable   = t15_output_ch2_en,
	.ch2_disable  = t15_output_ch2_di,
	.main_enable  = t15_output_main_en,
	.main_disable = t15_output_main_di,
};

static tim15_run t15_run = {
	.init_by_ticks        = t15_init_by_ticks,
	.init_by_freq         = t15_init_by_freq,
	.init_freq            = t15_init_freq,

	.start                = t15_start,
	.stop                 = t15_stop,

	.config_pwm           = t15_config_pwm,
	.enable_complementary = t15_enable_complementary,
	.config_deadtime      = t15_config_deadtime,
	.set_pulse            = t15_set_pulse,
	.config_capture       = t15_config_capture,
	.get_capture          = t15_get_capture
};

static TIM15_Handle t15_instance = {
	.reg = TIM15,
	.par = &t15_par,
	.flag = &t15_int,
	.output = &t15_out,
	.run = &t15_run,
};

TIM15_Handle* tim15(void) {
    return &t15_instance;
}
/*** EOF ***/
