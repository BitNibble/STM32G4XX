/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM16_H
	#define STM32GXXX_TIM16_H

#include "stm32g473vet6.h"

typedef enum {
    TIM16_CH1 = 0
} tim16_ch_t;

typedef enum {
    TIM16_PWM_MODE_1 = 6,
    TIM16_PWM_MODE_2 = 7
} tim16_pwm_mode_t;

typedef enum {
    TIM16_IC_RISING  = 0,
    TIM16_IC_FALLING = 1,
    TIM16_IC_BOTH    = 2
} tim16_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
	uint16_t repetition;
} tim16_parameter;

typedef const struct {
	void (*u_enable)(void);
	void (*u_disable)(void);
	void (*cc1_enable)(void);
	void (*cc1_disable)(void);
} tim16_interrupt;

typedef const struct {
	void (*ch1_enable)(void);
	void (*ch1_disable)(void);
	void (*ch1n_enable)(void);
	void (*ch1n_disable)(void);
	void (*main_enable)(void);
	void (*main_disable)(void);
} tim16_output;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);

	void (*config_pwm)(tim16_ch_t ch, tim16_pwm_mode_t mode, uint16_t pulse_width);
	void (*enable_complementary)(tim16_ch_t ch, uint8_t enable_main, uint8_t enable_comp);
	void (*config_deadtime)(uint8_t deadtime_value);
	void (*set_pulse)(tim16_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim16_ch_t ch, tim16_ic_edge_t edge);
	uint16_t (*get_capture)(tim16_ch_t ch);
} tim16_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim16_parameter* par;
	tim16_interrupt* flag;
	tim16_output* output;
	tim16_run* run;
} TIM16_Handle;

TIM16_Handle* tim16(void);

#endif
/*** EOF ***/
