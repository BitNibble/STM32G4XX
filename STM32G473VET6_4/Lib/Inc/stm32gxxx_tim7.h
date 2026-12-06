/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM7_H
	#define STM32GXXX_TIM7_H

#include "stm32g473vet6.h"

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
} tim7_parameter;

typedef const struct {
	void (*u_enable)(void);
	void (*u_disable)(void);
} tim7_interrupt;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);
} tim7_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim7_parameter* par;
	tim7_interrupt* flag;
	tim7_run* run;
} TIM7_Handle;

TIM7_Handle* tim7(void);

#endif
/*** EOF ***/
