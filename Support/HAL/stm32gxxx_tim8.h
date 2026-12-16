/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM8_H
	#define STM32GXXX_TIM8_H

#include "stm32g473vet6.h"

typedef enum {
    TIM8_CH1 = 0,
    TIM8_CH2,
    TIM8_CH3,
    TIM8_CH4
} tim8_ch_t;

typedef enum {
    TIM8_PWM_MODE_1 = 6,
    TIM8_PWM_MODE_2 = 7
} tim8_pwm_mode_t;

typedef enum {
    TIM8_IC_RISING  = 0,
    TIM8_IC_FALLING = 1,
    TIM8_IC_BOTH    = 2
} tim8_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
	uint16_t repetition;
} tim8_parameter;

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
} tim8_interrupt;

typedef const struct {
	void (*ch1_enable)(void);
	void (*ch1_disable)(void);
	void (*ch1n_enable)(void);
	void (*ch1n_disable)(void);
	void (*ch2_enable)(void);
	void (*ch2_disable)(void);
	void (*ch2n_enable)(void);
	void (*ch2n_disable)(void);
	void (*ch3_enable)(void);
	void (*ch3_disable)(void);
	void (*ch3n_enable)(void);
	void (*ch3n_disable)(void);
	void (*ch4_enable)(void);
	void (*ch4_disable)(void);
	void (*main_enable)(void);
	void (*main_disable)(void);
} tim8_output;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);

	void (*config_pwm)(tim8_ch_t ch, tim8_pwm_mode_t mode, uint16_t pulse_width);
	void (*enable_complementary)(tim8_ch_t ch, uint8_t enable_main, uint8_t enable_comp);
	void (*config_deadtime)(uint8_t deadtime_value);
	void (*set_pulse)(tim8_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim8_ch_t ch, tim8_ic_edge_t edge);
	uint16_t (*get_capture)(tim8_ch_t ch);
} tim8_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim8_parameter* par;
	tim8_interrupt* flag;
	tim8_output* output;
	tim8_run* run;
} TIM8_Handle;

TIM8_Handle* tim8(void);

#endif
/*** EOF ***/
