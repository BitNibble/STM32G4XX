/**********************************************************************
stm32g4_hw.h
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family
**********************************************************************/
#ifndef STM32G4_HW_H
#define STM32G4_HW_H

#include <stm32g4xx.h>

/*** Define & Macro Constants ***/
#define ZERO 0
#define ONE 1UL
#define TWO 2UL
#define NIBBLE_BITS 4UL
#define BYTE_BITS 8UL
#define DBYTE_BITS 16UL
#define WORD_BITS 32UL
#define DWORD_BITS 64UL

typedef union{
	struct UN8bit{
		uint8_t bit0:1;
		uint8_t bit1:1;
		uint8_t bit2:1;
		uint8_t bit3:1;
		uint8_t bit4:1;
		uint8_t bit5:1;
		uint8_t bit6:1;
		uint8_t bit7:1;
	}par;
	uint8_t var;
}U_byte;

typedef union{
	struct UN16bit{
		uint8_t l;
		uint8_t h;
	}par;
	uint16_t var;
}U_dbyte;

typedef union{
	struct UN32bit{
		uint16_t l;
		uint16_t h;
	}par;
	uint32_t var;
}U_word;

typedef union{
	struct UN64bit{
		uint32_t l;
		uint32_t h;
	}par;
	uint64_t var;
}U_dword;

/*** DEV PERIPHERAL BLOCKS ***/
typedef const struct {
	NVIC_Type*      nvic;
	SCB_Type*       scb;
	SysTick_Type*   systick;
	DWT_Type*       dwt;
	ITM_Type*       itm;
	TPI_Type*       tpi;
	MPU_Type*       mpu;
	CoreDebug_Type* coredebug;
	RCC_TypeDef*    rcc;
	FLASH_TypeDef*  flash;
	PWR_TypeDef*    pwr;
	SYSCFG_TypeDef* syscfg;
	EXTI_TypeDef*   exti;
	CRC_TypeDef*    crc;
	IWDG_TypeDef*   iwdg;
	WWDG_TypeDef*   wwdg;
} DEV_core;

typedef const struct {
	GPIO_TypeDef* a;
	GPIO_TypeDef* b;
	GPIO_TypeDef* c;
	#ifdef GPIOD
	GPIO_TypeDef* d;
	#endif
	#ifdef GPIOE
	GPIO_TypeDef* e;
	#endif
	#ifdef GPIOF
	GPIO_TypeDef* f;
	#endif
	#ifdef GPIOG
	GPIO_TypeDef* g;
	#endif
} DEV_gpio;

typedef const struct {
	DMA_TypeDef*               dma1;
	DMA_Channel_TypeDef*       dma1_ch1;
	DMA_Channel_TypeDef*       dma1_ch2;
	DMA_Channel_TypeDef*       dma1_ch3;
	DMA_Channel_TypeDef*       dma1_ch4;
	DMA_Channel_TypeDef*       dma1_ch5;
	DMA_Channel_TypeDef*       dma1_ch6;
	#ifdef DMA1_Channel7
	DMA_Channel_TypeDef*       dma1_ch7;
	#endif
	#ifdef DMA1_Channel8
	DMA_Channel_TypeDef*       dma1_ch8;
	#endif

	#ifdef DMA2
	DMA_TypeDef*               dma2;
	DMA_Channel_TypeDef*       dma2_ch1;
	DMA_Channel_TypeDef*       dma2_ch2;
	DMA_Channel_TypeDef*       dma2_ch3;
	DMA_Channel_TypeDef*       dma2_ch4;
	DMA_Channel_TypeDef*       dma2_ch5;
	DMA_Channel_TypeDef*       dma2_ch6;
	#ifdef DMA2_Channel7
	DMA_Channel_TypeDef*       dma2_ch7;
	#endif
	#ifdef DMA2_Channel8
	DMA_Channel_TypeDef*       dma2_ch8;
	#endif
	#endif

	DMAMUX_Channel_TypeDef*    dmamux1;
	DMAMUX_Channel_TypeDef*    dmamux1_ch0;
	DMAMUX_Channel_TypeDef*    dmamux1_ch1;
	DMAMUX_Channel_TypeDef*    dmamux1_ch2;
	DMAMUX_Channel_TypeDef*    dmamux1_ch3;
	DMAMUX_Channel_TypeDef*    dmamux1_ch4;
	DMAMUX_Channel_TypeDef*    dmamux1_ch5;
	DMAMUX_Channel_TypeDef*    dmamux1_ch6;
	DMAMUX_Channel_TypeDef*    dmamux1_ch7;
	DMAMUX_RequestGen_TypeDef* dmamux_rg0;
} DEV_dma;

typedef const struct {
	/* Advanced */
	TIM_TypeDef*   tim1;
	#ifdef TIM8
	TIM_TypeDef*   tim8;
	#endif
	#ifdef TIM20
	TIM_TypeDef*   tim20;
	#endif
	/* General Purpose */
	TIM_TypeDef*   tim2;
	TIM_TypeDef*   tim3;
	#ifdef TIM4
	TIM_TypeDef*   tim4;
	#endif
	#ifdef TIM5
	TIM_TypeDef*   tim5;
	#endif
	/* Basic */
	TIM_TypeDef*   tim6;
	TIM_TypeDef*   tim7;
	/* Lite & Low-Power */
	TIM_TypeDef*   tim15;
	TIM_TypeDef*   tim16;
	TIM_TypeDef*   tim17;
	LPTIM_TypeDef* lptim1;
} DEV_tim;

typedef const struct {
	USART_TypeDef* usart1;
	USART_TypeDef* usart2;
	#ifdef USART3
	USART_TypeDef* usart3;
	#endif
	#ifdef UART4
	USART_TypeDef* uart4;
	#endif
	#ifdef UART5
	USART_TypeDef* uart5;
	#endif
	USART_TypeDef* lpuart1;
} DEV_usart;

typedef const struct {
	SPI_TypeDef* spi1;
	SPI_TypeDef* spi2;
	#ifdef SPI3
	SPI_TypeDef* spi3;
	#endif
	#ifdef SPI4
	SPI_TypeDef* spi4;
	#endif
} DEV_spi;

typedef const struct {
	I2C_TypeDef* i2c1;
	I2C_TypeDef* i2c2;
	#ifdef I2C3
	I2C_TypeDef* i2c3;
	#endif
	#ifdef I2C4
	I2C_TypeDef* i2c4;
	#endif
} DEV_i2c;

typedef const struct {
	ADC_TypeDef*        adc1;
	#ifdef ADC2
	ADC_TypeDef*        adc2;
	#endif
	#ifdef ADC3
	ADC_TypeDef*        adc3;
	#endif
	#ifdef ADC4
	ADC_TypeDef*        adc4;
	#endif
	#ifdef ADC5
	ADC_TypeDef*        adc5;
	#endif
	ADC_Common_TypeDef* adc12_common;
	#ifdef ADC345_COMMON
	ADC_Common_TypeDef* adc345_common;
	#endif
} DEV_adc;

typedef const struct {
	DAC_TypeDef*   dac1;
	#ifdef DAC2
	DAC_TypeDef*   dac2;
	#endif
	#ifdef DAC3
	DAC_TypeDef*   dac3;
	#endif
	#ifdef DAC4
	DAC_TypeDef*   dac4;
	#endif
	COMP_TypeDef*  comp1;
	OPAMP_TypeDef* opamp;
} DEV_dac;

typedef const struct {
	CORDIC_TypeDef* cordic;
	FMAC_TypeDef*   fmac;
} DEV_math;

typedef const struct {
	#ifdef FDCAN1
	FDCAN_GlobalTypeDef* fdcan1;
	#endif
	#ifdef FDCAN2
	FDCAN_GlobalTypeDef* fdcan2;
	#endif
	#ifdef FDCAN3
	FDCAN_GlobalTypeDef* fdcan3;
	#endif
	#ifdef USB
	USB_TypeDef*         usb;
	#endif
	CRS_TypeDef*         crs;
	#ifdef RNG
	RNG_TypeDef*         rng;
	#endif
	#ifdef SAI1
	SAI_TypeDef*         sai1;
	#endif
	#ifdef QUADSPI
	QUADSPI_TypeDef*     qspi;
	#endif
	#ifdef FMC_Bank1_R_BASE
	FMC_Bank1_TypeDef*   fmc;
	#endif
} DEV_ext;

#endif
/*** EOF ***/

