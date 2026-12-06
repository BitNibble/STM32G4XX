/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM5_H
	#define STM32GXXX_TIM5_H

#include "stm32g473vet6.h"

typedef enum {
    TIM5_CH1 = 0,
    TIM5_CH2,
    TIM5_CH3,
    TIM5_CH4
} tim5_ch_t;

typedef enum {
    TIM5_PWM_MODE_1 = 6,
    TIM5_PWM_MODE_2 = 7
} tim5_pwm_mode_t;

typedef enum {
    TIM5_IC_RISING  = 0,
    TIM5_IC_FALLING = 1,
    TIM5_IC_BOTH    = 2
} tim5_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint32_t autoreload;
} tim5_parameter;

typedef const struct {
	void (*u_enable)(void);
	void (*u_disable)(void);
	void (*t_enable)(void);
	void (*t_disable)(void);
	void (*cc1_enable)(void);
	void (*cc1_disable)(void);
	void (*cc2_enable)(void);
	void (*cc2_disable)(void);
	void (*cc3_enable)(void);
	void (*cc3_disable)(void);
	void (*cc4_enable)(void);
	void (*cc4_disable)(void);
} tim5_interrupt;

typedef const struct {
	void (*ch1_enable)(void);
	void (*ch1_disable)(void);
	void (*ch2_enable)(void);
	void (*ch2_disable)(void);
	void (*ch3_enable)(void);
	void (*ch3_disable)(void);
	void (*ch4_enable)(void);
	void (*ch4_disable)(void);
} tim5_output;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint32_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);

	void (*config_pwm)(tim5_ch_t ch, tim5_pwm_mode_t mode, uint32_t pulse_width);
	void (*set_pulse)(tim5_ch_t ch, uint32_t pulse_width);
	void (*config_capture)(tim5_ch_t ch, tim5_ic_edge_t edge);
	uint32_t (*get_capture)(tim5_ch_t ch);
} tim5_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim5_parameter* par;
	tim5_interrupt* flag;
	tim5_output* output;
	tim5_run* run;
} TIM5_Handle;

TIM5_Handle* tim5(void);

#endif
/*** EOF ***/
