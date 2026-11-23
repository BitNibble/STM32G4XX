/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family
Date:     21062026
**********************************************************************/
#ifndef STM32GXXX_TIM1_H
	#define STM32GXXX_TIM1_H

#include "stm32g473vet6.h"

typedef enum {
    TIM1_CH1 = 0,
    TIM1_CH2,
    TIM1_CH3,
    TIM1_CH4
} tim1_ch_t;

typedef enum {
    PWM_MODE_1 = 6,
    PWM_MODE_2 = 7
} pwm_mode_t;

typedef enum {
    IC_RISING  = 0,
    IC_FALLING = 1,
    IC_BOTH    = 2
} ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
	uint16_t repetition;
} tim1_par;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*interrupt_u_enable)(void);
	void (*interrupt_u_disable)(void);
	void (*interrupt_t_enable)(void);
	void (*interrupt_t_disable)(void);
	void (*interrupt_cc1_enable)(void);
	void (*interrupt_cc1_disable)(void);
	void (*interrupt_cc2_enable)(void);
	void (*interrupt_cc2_disable)(void);
	void (*interrupt_cc3_enable)(void);
	void (*interrupt_cc3_disable)(void);
	void (*interrupt_cc4_enable)(void);
	void (*interrupt_cc4_disable)(void);

	void (*start)(void);
	void (*stop)(void);

	void (*config_pwm)(tim1_ch_t ch, pwm_mode_t mode, uint16_t pulse_width);
	void (*enable_complementary)(tim1_ch_t ch, uint8_t enable_main, uint8_t enable_comp);
	void (*config_deadtime)(uint8_t deadtime_value);
	void (*set_pulse)(tim1_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim1_ch_t ch, ic_edge_t edge);
	uint16_t (*get_capture)(tim1_ch_t ch);
} tim1_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim1_par* par;
	tim1_run* run;
} TIM1_Handle;

TIM1_Handle* tim1(void);

#endif

/*** EOF ***/
