/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM3_H
	#define STM32GXXX_TIM3_H

#include "stm32g473vet6.h"

typedef enum {
    TIM3_CH1 = 0,
    TIM3_CH2,
    TIM3_CH3,
    TIM3_CH4
} tim3_ch_t;

typedef enum {
    TIM3_PWM_MODE_1 = 6,
    TIM3_PWM_MODE_2 = 7
} tim3_pwm_mode_t;

typedef enum {
    TIM3_IC_RISING  = 0,
    TIM3_IC_FALLING = 1,
    TIM3_IC_BOTH    = 2
} tim3_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
} tim3_parameter;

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
} tim3_interrupt;

typedef const struct {
	void (*ch1_enable)(void);
	void (*ch1_disable)(void);
	void (*ch2_enable)(void);
	void (*ch2_disable)(void);
	void (*ch3_enable)(void);
	void (*ch3_disable)(void);
	void (*ch4_enable)(void);
	void (*ch4_disable)(void);
} tim3_output;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);

	void (*config_pwm)(tim3_ch_t ch, tim3_pwm_mode_t mode, uint16_t pulse_width);
	void (*set_pulse)(tim3_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim3_ch_t ch, tim3_ic_edge_t edge);
	uint16_t (*get_capture)(tim3_ch_t ch);
} tim3_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim3_parameter* par;
	tim3_interrupt* flag;
	tim3_output* output;
	tim3_run* run;
} TIM3_Handle;

TIM3_Handle* tim3(void);

#endif
/*** EOF ***/
