/******************************************************************************
	STM32 GXXX ADC1
Author: <sergio.salazar.santos@gmail.com>
License: GNU General Public License
Hardware: STM32-GXXX
Date: 02072026
*******************************************************************************/
#ifndef STM32GXXX_ADC1_H
	#define STM32GXXX_ADC1_H

/*** LIBRARY ***/
#include "stm32g473vet6.h"

/*** ADC1 PARAMETER ***/
typedef struct {
	uint8_t var_1;
	uint8_t var_2;
}adc1_par;
/*** ADC1 V-TABLE ***/
typedef const struct {
	void (*_init)(void);
	void (*_cal_single)(void);
	void (*_cal_differential)(void);
	void (*_enable)(void);
	int (*_disable)(void);
	void (*temp_init)(void);
	uint16_t (*temp_read_raw)(void);
	float (*temp_to_celsius)(uint16_t raw);
	float (*temp_read_celsius)(void);
}adc1_run;
/*** ADC1 HANDLER ***/
typedef const struct {
	ADC_Common_TypeDef* common_reg;
	ADC_TypeDef* reg;
	adc1_par* par;
	adc1_run* run;
}ADC1_Handle;

/*** ADC1 ACCESSOR FUNCTION ***/
ADC1_Handle* adc1(void);

#endif

/*** EOF ***/

