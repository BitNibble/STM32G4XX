/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM20_H
	#define STM32GXXX_TIM20_H

#include "stm32g473vet6.h"

typedef enum {
    TIM20_CH1 = 0,
    TIM20_CH2,
    TIM20_CH3,
    TIM20_CH4
} tim20_ch_t;

typedef enum {
    TIM20_PWM_MODE_1 = 6,
    TIM20_PWM_MODE_2 = 7
} tim20_pwm_mode_t;

typedef enum {
    TIM20_IC_RISING  = 0,
    TIM20_IC_FALLING = 1,
    TIM20_IC_BOTH    = 2
} tim20_ic_edge_t;

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
	uint16_t repetition;
} tim20_par;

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

	void (*config_pwm)(tim20_ch_t ch, tim20_pwm_mode_t mode, uint16_t pulse_width);
	void (*enable_complementary)(tim20_ch_t ch, uint8_t enable_main, uint8_t enable_comp);
	void (*config_deadtime)(uint8_t deadtime_value);
	void (*set_pulse)(tim20_ch_t ch, uint16_t pulse_width);
	void (*config_capture)(tim20_ch_t ch, tim20_ic_edge_t edge);
	uint16_t (*get_capture)(tim20_ch_t ch);
} tim20_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim20_par* par;
	tim20_run* run;
} TIM20_Handle;

TIM20_Handle* tim20(void);

#endif
/*** EOF ***/
