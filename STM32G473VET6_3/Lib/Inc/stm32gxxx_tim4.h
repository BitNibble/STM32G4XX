/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM4_H
	#define STM32GXXX_TIM4_H

#include "stm32g473vet6.h"

typedef enum {
    TIM4_CH1 = 0,
    TIM4_CH2,
    TIM4_CH3,
    TIM4_CH4
} tim4_ch_t;

typedef enum {
    TIM4_PWM_MODE_1 = 6,
    TIM4_PWM_MODE_2 = 7
} tim4_pwm_mode_t;

typedef enum {
    TIM4_IC_RISING  = 0,
    TIM4_IC_FALLING = 1,
    TIM4_IC_BOTH    = 2
} tim4_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
} tim4_par;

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

	void (*config_pwm)(tim4_ch_t ch, tim4_pwm_mode_t mode, uint16_t pulse_width);
	void (*set_pulse)(tim4_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim4_ch_t ch, tim4_ic_edge_t edge);
	uint16_t (*get_capture)(tim4_ch_t ch);
} tim4_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim4_par* par;
	tim4_run* run;
} TIM4_Handle;

TIM4_Handle* tim4(void);

#endif
/*** EOF ***/
