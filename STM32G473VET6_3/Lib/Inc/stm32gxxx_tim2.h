/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM2_H
	#define STM32GXXX_TIM2_H

#include "stm32g473vet6.h"

typedef enum {
    TIM2_CH1 = 0,
    TIM2_CH2,
    TIM2_CH3,
    TIM2_CH4
} tim2_ch_t;

typedef enum {
    TIM2_PWM_MODE_1 = 6,
    TIM2_PWM_MODE_2 = 7
} tim2_pwm_mode_t;

typedef enum {
    TIM2_IC_RISING  = 0,
    TIM2_IC_FALLING = 1,
    TIM2_IC_BOTH    = 2
} tim2_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint32_t autoreload;
} tim2_par;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint32_t autoreload);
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

	void (*config_pwm)(tim2_ch_t ch, tim2_pwm_mode_t mode, uint32_t pulse_width);
	void (*set_pulse)(tim2_ch_t ch, uint32_t pulse_width);
	void (*config_capture)(tim2_ch_t ch, tim2_ic_edge_t edge);
	uint32_t (*get_capture)(tim2_ch_t ch);
} tim2_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim2_par* par;
	tim2_run* run;
} TIM2_Handle;

TIM2_Handle* tim2(void);

#endif
/*** EOF ***/
