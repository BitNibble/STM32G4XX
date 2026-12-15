/******************************************************************************
	STM32 GXXX RCC
Author: <sergio.salazar.santos@gmail.com>
License: GNU General Public License
Hardware: STM32-GXXX
Date: 04062026
*******************************************************************************/
#ifndef STM32GXXX_RCC_H
	#define STM32GXXX_RCC_H
/*** Library ***/
#include "stm32g473vet6.h"
/*** RCC V-TABLE ***/
typedef const struct {
	void (*init)(void);
	void (*henable)(uint8_t hclock);
	void (*hselect)(uint8_t sysclk);
	void (*lenable)(uint8_t lclock);
	void (*lselect)(uint8_t lclock);
	void (*prescaler)(uint16_t ahbpre, uint8_t ppre1, uint8_t ppre2);
	void (*pll_par)(uint8_t pllm, uint16_t plln, uint8_t pllp, uint8_t pllq, uint8_t pllr);
	void (*pll_enable)(void);
}STM32GXXX_RCC_run;
/*** RCC HANDLER ***/
typedef const struct
{
	RCC_TypeDef* reg;
	STM32GXXX_RCC_run* run;
}RCC_Handle;

/*** RCC ACCESSOR FUNCTION ***/
RCC_Handle* rcc(void);

#endif

/*** EOF ***/

/******
1º Sequence
2º Scope
	- Library Scope
	- File Scope
	- Function Scope
	- Precedence Scope
3º Pointer and Variable
4º Casting
******/

