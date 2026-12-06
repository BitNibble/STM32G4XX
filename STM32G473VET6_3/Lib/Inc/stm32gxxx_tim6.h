/**********************************************************************
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family (STM32G473)
Date:     22112026
**********************************************************************/
#ifndef STM32GXXX_TIM6_H
	#define STM32GXXX_TIM6_H

#include "stm32g473vet6.h"

typedef struct {
	uint16_t prescaler;
	uint16_t autoreload;
} tim6_parameter;

typedef const struct {
	void (*u_enable)(void);
	void (*u_disable)(void);
} tim6_interrupt;

typedef const struct {
	void (*init_by_ticks)(uint16_t prescaler, uint16_t autoreload);
	void (*init_by_freq)(uint16_t prescaler, uint32_t target_freq_hz);
	void (*init_freq)(uint32_t target_freq_hz);

	void (*start)(void);
	void (*stop)(void);
} tim6_run;

typedef const struct {
	TIM_TypeDef* reg;
	tim6_parameter* par;
	tim6_interrupt* flag;
	tim6_run* run;
} TIM6_Handle;

TIM6_Handle* tim6(void);

#endif
/*** EOF ***/
