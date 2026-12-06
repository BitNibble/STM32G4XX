/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#include "stm32gxxx_tim6.h"

static tim6_parameter t6_par = {
	.prescaler  = 119U,
	.autoreload = 19999U
};

static void t6_init_by_ticks(uint16_t prescaler, uint16_t autoreload) {
    TIM6->PSC = prescaler;
    TIM6->ARR = autoreload;

    t6_par.prescaler  = prescaler;
    t6_par.autoreload = autoreload;

    SET_BIT(TIM6->CR1, TIM_CR1_ARPE);
    SET_BIT(TIM6->EGR, TIM_EGR_UG);
    TIM6->SR = ~TIM_SR_UIF;

    (void)TIM6->SR;
}

static void t6_init_by_freq(uint16_t prescaler, uint32_t target_freq_hz) {
    if (target_freq_hz == 0U) return;

    uint32_t tim_input_clk = dev()->get->timclk1();
    uint32_t clock_step = tim_input_clk / ((uint32_t)prescaler + 1U);
    uint32_t calculated_arr = (clock_step > target_freq_hz) ? ((clock_step / target_freq_hz) - 1U) : 0U;

    if (calculated_arr > 65535U) {
        calculated_arr = 65535U;
    }

    t6_init_by_ticks(prescaler, (uint16_t)calculated_arr);
}

static void t6_init_freq(uint32_t target_freq_hz) {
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

	t6_init_by_ticks((uint16_t)psc, (uint16_t)arr);
}

static void t6_interrupt_u_en(void)  { SET_BIT(TIM6->DIER, TIM_DIER_UIE); }
static void t6_interrupt_u_di(void)  { CLEAR_BIT(TIM6->DIER, TIM_DIER_UIE); }
static void t6_start(void)           { SET_BIT(TIM6->CR1, TIM_CR1_CEN); }
static void t6_stop(void)            { CLEAR_BIT(TIM6->CR1, TIM_CR1_CEN); }

static tim6_interrupt t6_int = {
	.u_enable  = t6_interrupt_u_en,
	.u_disable = t6_interrupt_u_di,
};

static tim6_run t6_run = {
	.init_by_ticks       = t6_init_by_ticks,
	.init_by_freq        = t6_init_by_freq,
	.init_freq           = t6_init_freq,

	.start               = t6_start,
	.stop                = t6_stop
};

static TIM6_Handle t6_instance = {
	.reg = TIM6,
	.par = &t6_par,
	.flag = &t6_int,
	.run = &t6_run,
};

TIM6_Handle* tim6(void) {
    return &t6_instance;
}
/*** EOF ***/
