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
} tim8_par;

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

	void (*config_pwm)(tim8_ch_t ch, tim8_pwm_mode_t mode, uint16_t pulse_width);
	void (*enable_complementary)(tim8_ch_t ch, uint8_t enable_main, uint8_t enable_comp);
	void (*config_deadtime)(uint8_t deadtime_value);
	void (*set_pulse)(tim8_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim8_ch_t ch, tim8_ic_edge_t edge);
	uint16_t (*get_capture)(tim8_ch_t ch);
} tim8_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim8_par* par;
	tim8_run* run;
} TIM8_Handle;

TIM8_Handle* tim8(void);

#endif
/*** EOF ***/
