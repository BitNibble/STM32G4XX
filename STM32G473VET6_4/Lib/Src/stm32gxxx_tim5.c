/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim5.h"

static tim5_parameter t5_par = {
	.prescaler  = 119U,
	.autoreload = 19999U
};

static void t5_init_by_ticks(uint16_t prescaler, uint32_t autoreload) {
    TIM5->PSC = prescaler;
    TIM5->ARR = autoreload;

    t5_par.prescaler  = prescaler;
    t5_par.autoreload = autoreload;

    SET_BIT(TIM5->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM5->EGR, TIM_EGR_UG);
    TIM5->SR = ~TIM_SR_UIF;

    (void)TIM5->SR;
}

static void t5_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk1();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 0xFFFFFFFFU) {
        calculated_arr = 0xFFFFFFFFU;
    }

    t5_init_by_ticks(prescaler, (uint32_t)calculated_arr);
}

static void t5_init_freq(uint32_t target_freq_hz) {
	if (target_freq_hz == 0U) return;

	uint32_t tim_input_clk = dev()->get->timclk1();
	if (target_freq_hz > tim_input_clk) {
	    target_freq_hz = tim_input_clk;
	}

	uint32_t total_ticks = (tim_input_clk + (target_freq_hz / 2U)) / target_freq_hz;
	uint32_t psc = 0U;
	uint32_t arr = (total_ticks > 0U) ? (total_ticks - 1U) : 0U;

	t5_init_by_ticks((uint16_t)psc, arr);
}

static void t5_interrupt_u_en(void)   { SET_BIT(TIM5->DIER, TIM_DIER_UIE); }
static void t5_interrupt_u_di(void)   { CLEAR_BIT(TIM5->DIER, TIM_DIER_UIE); }
static void t5_interrupt_t_en(void)   { SET_BIT(TIM5->DIER, TIM_DIER_TIE); }
static void t5_interrupt_t_di(void)   { CLEAR_BIT(TIM5->DIER, TIM_DIER_TIE); }
static void t5_interrupt_cc1_en(void) { SET_BIT(TIM5->DIER, TIM_DIER_CC1IE); }
static void t5_interrupt_cc1_di(void) { CLEAR_BIT(TIM5->DIER, TIM_DIER_CC1IE); }
static void t5_interrupt_cc2_en(void) { SET_BIT(TIM5->DIER, TIM_DIER_CC2IE); }
static void t5_interrupt_cc2_di(void) { CLEAR_BIT(TIM5->DIER, TIM_DIER_CC2IE); }
static void t5_interrupt_cc3_en(void) { SET_BIT(TIM5->DIER, TIM_DIER_CC3IE); }
static void t5_interrupt_cc3_di(void) { CLEAR_BIT(TIM5->DIER, TIM_DIER_CC3IE); }
static void t5_interrupt_cc4_en(void) { SET_BIT(TIM5->DIER, TIM_DIER_CC4IE); }
static void t5_interrupt_cc4_di(void) { CLEAR_BIT(TIM5->DIER, TIM_DIER_CC4IE); }

static void t5_start(void) { SET_BIT(TIM5->CR1, TIM_CR1_CEN); }
static void t5_stop(void)  { CLEAR_BIT(TIM5->CR1, TIM_CR1_CEN); }

static void t5_set_pulse(tim5_ch_t ch, uint32_t pulse_width) {
    switch (ch) {
        case TIM5_CH1: TIM5->CCR1 = pulse_width; break;
        case TIM5_CH2: TIM5->CCR2 = pulse_width; break;
        case TIM5_CH3: TIM5->CCR3 = pulse_width; break;
        case TIM5_CH4: TIM5->CCR4 = pulse_width; break;
        default: break;
    }
}

static void t5_config_pwm(tim5_ch_t ch, tim5_pwm_mode_t mode, uint32_t pulse_width) {
    if (ch > TIM5_CH4) return;

    CLEAR_BIT(TIM5->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM5_CH3) ? &TIM5->CCMR1 : &TIM5->CCMR2;
    uint32_t shift = (ch == TIM5_CH1 || ch == TIM5_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (((uint32_t)mode << 4U) | (1U << 3U)) << shift;

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    t5_set_pulse(ch, pulse_width);
    SET_BIT(TIM5->CCER, (TIM_CCER_CC1E << (ch * 4U)));
}

static void t5_config_capture(tim5_ch_t ch, tim5_ic_edge_t edge) {
    if (ch > TIM5_CH4) return;

    CLEAR_BIT(TIM5->CCER, (TIM_CCER_CC1E << (ch * 4U)));

    volatile uint32_t* ccmr = (ch < TIM5_CH3) ? &TIM5->CCMR1 : &TIM5->CCMR2;
    uint32_t shift = (ch == TIM5_CH1 || ch == TIM5_CH3) ? 0U : 8U;

    uint32_t ccmr_mask = (0xFFU << shift);
    uint32_t ccmr_val  = (0x01U << shift);

    MODIFY_REG(*ccmr, ccmr_mask, ccmr_val);

    uint32_t ccer_shift = (ch * 4U);
    uint32_t polarity_bits = 0U;

    if (edge == TIM5_IC_FALLING) {
        polarity_bits |= TIM_CCER_CC1P;
    } else if (edge == TIM5_IC_BOTH) {
        polarity_bits |= (TIM_CCER_CC1P | TIM_CCER_CC1NP);
    }

    MODIFY_REG(TIM5->CCER, ((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccer_shift), (polarity_bits << ccer_shift));
    SET_BIT(TIM5->CCER, (TIM_CCER_CC1E << ccer_shift));
}

static uint32_t t5_get_capture(tim5_ch_t ch) {
    switch (ch) {
        case TIM5_CH1: return (uint32_t)TIM5->CCR1;
        case TIM5_CH2: return (uint32_t)TIM5->CCR2;
        case TIM5_CH3: return (uint32_t)TIM5->CCR3;
        case TIM5_CH4: return (uint32_t)TIM5->CCR4;
        default:         return 0U;
    }
}

static tim5_interrupt t5_int = {
	.u_enable   = t5_interrupt_u_en,
	.u_disable  = t5_interrupt_u_di,
	.t_enable   = t5_interrupt_t_en,
	.t_disable  = t5_interrupt_t_di,
	.cc1_enable = t5_interrupt_cc1_en,
	.cc1_disable= t5_interrupt_cc1_di,
	.cc2_enable = t5_interrupt_cc2_en,
	.cc2_disable= t5_interrupt_cc2_di,
	.cc3_enable = t5_interrupt_cc3_en,
	.cc3_disable= t5_interrupt_cc3_di,
	.cc4_enable = t5_interrupt_cc4_en,
	.cc4_disable= t5_interrupt_cc4_di,
};

static void t5_output_ch1_en(void) { SET_BIT(TIM5->CCER, TIM_CCER_CC1E); }
static void t5_output_ch1_di(void) { CLEAR_BIT(TIM5->CCER, TIM_CCER_CC1E); }
static void t5_output_ch2_en(void) { SET_BIT(TIM5->CCER, TIM_CCER_CC2E); }
static void t5_output_ch2_di(void) { CLEAR_BIT(TIM5->CCER, TIM_CCER_CC2E); }
static void t5_output_ch3_en(void) { SET_BIT(TIM5->CCER, TIM_CCER_CC3E); }
static void t5_output_ch3_di(void) { CLEAR_BIT(TIM5->CCER, TIM_CCER_CC3E); }
static void t5_output_ch4_en(void) { SET_BIT(TIM5->CCER, TIM_CCER_CC4E); }
static void t5_output_ch4_di(void) { CLEAR_BIT(TIM5->CCER, TIM_CCER_CC4E); }

static tim5_output t5_out = {
	.ch1_enable  = t5_output_ch1_en,
	.ch1_disable = t5_output_ch1_di,
	.ch2_enable  = t5_output_ch2_en,
	.ch2_disable = t5_output_ch2_di,
	.ch3_enable  = t5_output_ch3_en,
	.ch3_disable = t5_output_ch3_di,
	.ch4_enable  = t5_output_ch4_en,
	.ch4_disable = t5_output_ch4_di,
};

static tim5_run t5_run = {
	.init_by_ticks        = t5_init_by_ticks,
	.init_by_freq         = t5_init_by_freq,
	.init_freq            = t5_init_freq,

	.start                = t5_start,
	.stop                 = t5_stop,

	.config_pwm           = t5_config_pwm,
	.set_pulse            = t5_set_pulse,
	.config_capture       = t5_config_capture,
	.get_capture          = t5_get_capture
};

static TIM5_Handle t5_instance = {
	.reg = TIM5,
	.par = &t5_par,
	.flag = &t5_int,
	.output = &t5_out,
	.run = &t5_run,
};

TIM5_Handle* tim5(void) {
    return &t5_instance;
}
/*** EOF ***/
