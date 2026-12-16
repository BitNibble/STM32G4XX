/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim20.h"

static tim20_parameter t20_par = {
	.prescaler  = 119U,
	.autoreload = 19999U,
	.repetition = 0U
};

static void t20_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM20->PSC = prescaler;
    TIM20->ARR = autoreload;
    TIM20->RCR = t20_par.repetition;

    t20_par.prescaler  = prescaler;
    t20_par.autoreload = autoreload;

    SET_BIT(TIM20->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM20->BDTR, TIM_BDTR_MOE);
    SET_BIT(TIM20->EGR, TIM_EGR_UG);
    TIM20->SR = ~TIM_SR_UIF;

    (void)TIM20->SR;
}

static void t20_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk2();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t20_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t20_init_freq(uint32_t target_freq_hz) {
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

	t20_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t20_interrupt_u_en(void)   { SET_BIT(TIM20->DIER, TIM_DIER_UIE); }
static void t20_interrupt_u_di(void)   { CLEAR_BIT(TIM20->DIER, TIM_DIER_UIE); }
static void t20_interrupt_t_en(void)   { SET_BIT(TIM20->DIER, TIM_DIER_TIE); }
static void t20_interrupt_t_di(void)   { CLEAR_BIT(TIM20->DIER, TIM_DIER_TIE); }
static void t20_interrupt_cc1_en(void) { SET_BIT(TIM20->DIER, TIM_DIER_CC1IE); }
static void t20_interrupt_cc1_di(void) { CLEAR_BIT(TIM20->DIER, TIM_DIER_CC1IE); }
static void t20_interrupt_cc2_en(void) { SET_BIT(TIM20->DIER, TIM_DIER_CC2IE); }
static void t20_interrupt_cc2_di(void) { CLEAR_BIT(TIM20->DIER, TIM_DIER_CC2IE); }
static void t20_interrupt_cc3_en(void) { SET_BIT(TIM20->DIER, TIM_DIER_CC3IE); }
static void t20_interrupt_cc3_di(void) { CLEAR_BIT(TIM20->DIER, TIM_DIER_CC3IE); }
static void t20_interrupt_cc4_en(void) { SET_BIT(TIM20->DIER, TIM_DIER_CC4IE); }
static void t20_interrupt_cc4_di(void) { CLEAR_BIT(TIM20->DIER, TIM_DIER_CC4IE); }

static void t20_start(void) { SET_BIT(TIM20->CR1, TIM_CR1_CEN); }
static void t20_stop(void)  { CLEAR_BIT(TIM20->CR1, TIM_CR1_CEN); }

static void t20_set_pulse(tim20_ch_t ch, uint16_t pulse_width) {
    switch (ch) {
        case TIM20_CH1: TIM20->CCR1 = pulse_width; break;
        case TIM20_CH2: TIM20->CCR2 = pulse_width; break;
        case TIM20_CH3: TIM20->CCR3 = pulse_width; break;
        case TIM20_CH4: TIM20->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t20_config_pwm(tim20_ch_t ch, tim20_pwm_mode_t mode, uint16_t pulse_width) {
    if (ch > TIM20_CH4) return;

    CLEAR_BIT(TIM20->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM20_CH3) ? &TIM20->CCMR1 : &TIM20->CCMR2;
    uint32_t shift = (ch == TIM20_CH1 || ch == TIM20_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t20_set_pulse(ch, pulse_width);
    SET_BIT(TIM20->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t20_enable_complementary(tim20_ch_t ch, uint8_t enable_main, uint8_t enable_comp) {
    if (ch > TIM20_CH4) return;

    uint32_t target_bits = 0U;
    uint32_t clear_bits  = 0U;
    uint32_t shift       = (ch * 4U);

    if (enable_main) target_bits |= TIM_CCER_CC1E;  else clear_bits |= TIM_CCER_CC1E;
    if (enable_comp && (ch < TIM20_CH4)) target_bits |= TIM_CCER_CC1NE; else clear_bits |= TIM_CCER_CC1NE;

    CLEAR_BIT(TIM20->CCER, (clear_bits << shift));
    SET_BIT(TIM20->CCER, (target_bits << shift));
}

static void t20_config_deadtime(uint8_t deadtime_value) {
    MODIFY_REG(TIM20->BDTR, TIM_BDTR_DTG, (uint32_t)deadtime_value);
}

static void t20_config_capture(tim20_ch_t ch, tim20_ic_edge_t edge) {
    if (ch > TIM20_CH4) return;

    CLEAR_BIT(TIM20->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM20_CH3) ? &TIM20->CCMR1 : &TIM20->CCMR2;
    uint32_t shift = (ch == TIM20_CH1 || ch == TIM20_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM20_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM20_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM20->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM20->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint16_t t20_get_capture(tim20_ch_t ch) {
    switch (ch) {
        case TIM20_CH1: return (uint16_t)TIM20->CCR1;
        case TIM20_CH2: return (uint16_t)TIM20->CCR2;
        case TIM20_CH3: return (uint16_t)TIM20->CCR3;
        case TIM20_CH4: return (uint16_t)TIM20->CCR4;
        default:         return 0U;
    }
}

static tim20_interrupt t20_int = {
	.u_enable   = t20_interrupt_u_en,
	.u_disable  = t20_interrupt_u_di,
	.t_enable   = t20_interrupt_t_en,
	.t_disable  = t20_interrupt_t_di,
	.cc1_enable = t20_interrupt_cc1_en,
	.cc1_disable= t20_interrupt_cc1_di,
	.cc2_enable = t20_interrupt_cc2_en,
	.cc2_disable= t20_interrupt_cc2_di,
	.cc3_enable = t20_interrupt_cc3_en,
	.cc3_disable= t20_interrupt_cc3_di,
	.cc4_enable = t20_interrupt_cc4_en,
	.cc4_disable= t20_interrupt_cc4_di,
};

static void t20_output_ch1_en(void)   { SET_BIT(TIM20->CCER, TIM_CCER_CC1E); }
static void t20_output_ch1_di(void)   { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC1E); }
static void t20_output_ch1n_en(void)  { SET_BIT(TIM20->CCER, TIM_CCER_CC1NE); }
static void t20_output_ch1n_di(void)  { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC1NE); }

static void t20_output_ch2_en(void)   { SET_BIT(TIM20->CCER, TIM_CCER_CC2E); }
static void t20_output_ch2_di(void)   { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC2E); }
static void t20_output_ch2n_en(void)  { SET_BIT(TIM20->CCER, TIM_CCER_CC2NE); }
static void t20_output_ch2n_di(void)  { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC2NE); }

static void t20_output_ch3_en(void)   { SET_BIT(TIM20->CCER, TIM_CCER_CC3E); }
static void t20_output_ch3_di(void)   { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC3E); }
static void t20_output_ch3n_en(void)  { SET_BIT(TIM20->CCER, TIM_CCER_CC3NE); }
static void t20_output_ch3n_di(void)  { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC3NE); }

static void t20_output_ch4_en(void)   { SET_BIT(TIM20->CCER, TIM_CCER_CC4E); }
static void t20_output_ch4_di(void)   { CLEAR_BIT(TIM20->CCER, TIM_CCER_CC4E); }

static void t20_output_main_en(void)  { SET_BIT(TIM20->BDTR, TIM_BDTR_MOE); }
static void t20_output_main_di(void)  { CLEAR_BIT(TIM20->BDTR, TIM_BDTR_MOE); }

static tim20_output t20_out = {
	.ch1_enable   = t20_output_ch1_en,
	.ch1_disable  = t20_output_ch1_di,
	.ch1n_enable  = t20_output_ch1n_en,
	.ch1n_disable = t20_output_ch1n_di,
	.ch2_enable   = t20_output_ch2_en,
	.ch2_disable  = t20_output_ch2_di,
	.ch2n_enable  = t20_output_ch2n_en,
	.ch2n_disable = t20_output_ch2n_di,
	.ch3_enable   = t20_output_ch3_en,
	.ch3_disable  = t20_output_ch3_di,
	.ch3n_enable  = t20_output_ch3n_en,
	.ch3n_disable = t20_output_ch3n_di,
	.ch4_enable   = t20_output_ch4_en,
	.ch4_disable  = t20_output_ch4_di,
	.main_enable  = t20_output_main_en,
	.main_disable = t20_output_main_di,
};

static tim20_run t20_run = {
	.init_by_ticks        = t20_init_by_ticks,
	.init_by_freq         = t20_init_by_freq,
	.init_freq            = t20_init_freq,

	.start                = t20_start,
	.stop                 = t20_stop,

	.config_pwm           = t20_config_pwm,
	.enable_complementary = t20_enable_complementary,
	.config_deadtime      = t20_config_deadtime,
	.set_pulse            = t20_set_pulse,
	.config_capture       = t20_config_capture,
	.get_capture          = t20_get_capture
};

static TIM20_Handle t20_instance = {
	.reg = TIM20,
	.par = &t20_par,
	.flag = &t20_int,
	.output = &t20_out,
	.run = &t20_run,
};

TIM20_Handle* tim20(void) {
    return &t20_instance;
}
/*** EOF ***/
