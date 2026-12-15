/**********************************************************************
stm32h5_dev.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32H503RBT6 (LQFP-64)
**********************************************************************/
#include "stm32h5_dev.h"

/*** Hardware Peripheral Blocks (Flash-resident) ***/
static DEV_core core_setup = {
	.nvic      = NVIC,
	.scb       = SCB,
	.systick   = SysTick,
	.dwt       = DWT,
	.itm       = ITM,
	.tpi       = TPI,
	.mpu       = MPU,
	.coredebug = DCB,
	.rcc       = RCC,
	.flash     = FLASH,
	.pwr       = PWR,
	.sbs       = SBS,        /* Replaces SYSCFG on H5 */
	.icache    = ICACHE,     /* Dedicated Instruction Cache */
	.exti      = EXTI,
	.crc       = CRC,
	.iwdg      = IWDG,
	.wwdg      = WWDG
};

static DEV_gpio gpio_setup = {
	.a = GPIOA,
	.b = GPIOB,
	.c = GPIOC,
	.d = GPIOD,
	.h = GPIOH               /* HSE crystal pins PH0/PH1 live here */
};

static DEV_dma dma_setup = {
	.gpdma1     = GPDMA1,
	.gpdma1_ch0 = GPDMA1_Channel0,
	.gpdma1_ch1 = GPDMA1_Channel1,
	.gpdma1_ch2 = GPDMA1_Channel2,
	.gpdma1_ch3 = GPDMA1_Channel3,
	.gpdma1_ch4 = GPDMA1_Channel4,
	.gpdma1_ch5 = GPDMA1_Channel5,
	.gpdma1_ch6 = GPDMA1_Channel6,
	.gpdma1_ch7 = GPDMA1_Channel7,
	.gpdma2     = GPDMA2,
	.gpdma2_ch0 = GPDMA2_Channel0,
	.gpdma2_ch1 = GPDMA2_Channel1,
	.gpdma2_ch2 = GPDMA2_Channel2,
	.gpdma2_ch3 = GPDMA2_Channel3,
	.gpdma2_ch4 = GPDMA2_Channel4,
	.gpdma2_ch5 = GPDMA2_Channel5,
	.gpdma2_ch6 = GPDMA2_Channel6,
	.gpdma2_ch7 = GPDMA2_Channel7
};

static DEV_tim tim_setup = {
	.tim1   = TIM1,
	.tim2   = TIM2,
	.tim3   = TIM3,
	.tim6   = TIM6,
	.tim7   = TIM7,
	.lptim1 = LPTIM1,
	.lptim2 = LPTIM2
};

static DEV_usart usart_setup = {
	.usart1  = USART1,
	.usart2  = USART2,
	.usart3  = USART3,
	.lpuart1 = LPUART1
};

static DEV_spi spi_setup = {
	.spi1 = SPI1,
	.spi2 = SPI2,
	.spi3 = SPI3
};

static DEV_i2c i2c_setup = {
	.i2c1 = I2C1,
	.i2c2 = I2C2,
	.i3c1 = I3C1,
	.i3c2 = I3C2
};

static DEV_adc adc_setup = {
	.adc1        = ADC1,
	.adc1_common = ADC1_COMMON
};

static DEV_dac dac_setup = {
	.dac1  = DAC1,
	.comp1 = COMP1,
	.opamp = OPAMP1
};

static DEV_ext ext_setup = {
	.fdcan1 = FDCAN1,
	.usb    = USB_DRD_FS,
	.crs    = CRS,
	.rng    = RNG,
	.dts    = DTS
};

/*** Clock Tree Inspection (H503 Split PLL1 & CFGR1/CFGR2) ***/
static inline uint32_t get_pll_source(void)
{
	uint32_t src = exe()->get_field(core_setup.rcc->PLL1CFGR, RCC_PLL1CFGR_PLL1SRC_Msk, RCC_PLL1CFGR_PLL1SRC_Pos);
	switch (src) {
		case 1U: return HSI_VALUE;  /* 64 MHz default (or divided via HSIDIV) */
		case 2U: return CSI_VALUE;  /* 4 MHz */
		case 3U: return HSE_VALUE;  /* 8 MHz on WeAct board */
		default: return 0U;
	}
}

static inline uint8_t get_pllm(void)
{
	return (uint8_t)exe()->get_field(core_setup.rcc->PLL1CFGR, RCC_PLL1CFGR_PLL1M_Msk, RCC_PLL1CFGR_PLL1M_Pos);
}

static inline uint16_t get_plln(void)
{
	return (uint16_t)(exe()->get_field(core_setup.rcc->PLL1DIVR, RCC_PLL1DIVR_PLL1N_Msk, RCC_PLL1DIVR_PLL1N_Pos) + 1U);
}

static inline uint8_t get_pllp(void)
{
	return (uint8_t)(exe()->get_field(core_setup.rcc->PLL1DIVR, RCC_PLL1DIVR_PLL1P_Msk, RCC_PLL1DIVR_PLL1P_Pos) + 1U);
}

static inline uint8_t get_pllq(void)
{
	return (uint8_t)(exe()->get_field(core_setup.rcc->PLL1DIVR, RCC_PLL1DIVR_PLL1Q_Msk, RCC_PLL1DIVR_PLL1Q_Pos) + 1U);
}

static inline uint8_t get_pllr(void)
{
	return (uint8_t)(exe()->get_field(core_setup.rcc->PLL1DIVR, RCC_PLL1DIVR_PLL1R_Msk, RCC_PLL1DIVR_PLL1R_Pos) + 1U);
}

static inline uint32_t get_pll_vco_in(void)
{
	uint32_t m = get_pllm();
	return (m == 0U) ? 0U : (get_pll_source() / m);
}

static inline uint32_t get_pll_vco_out(void)
{
	return get_pll_vco_in() * get_plln();
}

static inline uint32_t get_pllclk(void) /* PLL1_P drives SYSCLK on H5 */
{
	uint32_t p = get_pllp();
	return (p == 0U) ? 0U : (get_pll_vco_out() / p);
}

static inline uint32_t get_sysclk(void)
{
	uint32_t sws = exe()->get_field(core_setup.rcc->CFGR1, RCC_CFGR1_SWS_Msk, RCC_CFGR1_SWS_Pos);
	switch (sws) {
		case 0U: return HSI_VALUE;
		case 1U: return CSI_VALUE;
		case 2U: return HSE_VALUE;
		case 3U: return get_pllclk();
		default: return HSI_VALUE;
	}
}

static inline uint32_t get_hclk(void)
{
	static const uint16_t ahb_presc[16] = {1,1,1,1,1,1,1,1, 2,4,8,16,64,128,256,512};
	uint32_t hpre = exe()->get_field(core_setup.rcc->CFGR2, RCC_CFGR2_HPRE_Msk, RCC_CFGR2_HPRE_Pos);
	return get_sysclk() / ahb_presc[hpre & 0x0FU];
}

static inline uint32_t get_pclk1(void)
{
	static const uint8_t apb_presc[8] = {1,1,1,1, 2,4,8,16};
	uint32_t ppre1 = exe()->get_field(core_setup.rcc->CFGR2, RCC_CFGR2_PPRE1_Msk, RCC_CFGR2_PPRE1_Pos);
	return get_hclk() / apb_presc[ppre1 & 0x07U];
}

static inline uint32_t get_pclk2(void)
{
	static const uint8_t apb_presc[8] = {1,1,1,1, 2,4,8,16};
	uint32_t ppre2 = exe()->get_field(core_setup.rcc->CFGR2, RCC_CFGR2_PPRE2_Msk, RCC_CFGR2_PPRE2_Pos);
	return get_hclk() / apb_presc[ppre2 & 0x07U];
}

static inline uint32_t get_pclk3(void)
{
	static const uint8_t apb_presc[8] = {1,1,1,1, 2,4,8,16};
	uint32_t ppre3 = exe()->get_field(core_setup.rcc->CFGR2, RCC_CFGR2_PPRE3_Msk, RCC_CFGR2_PPRE3_Pos);
	return get_hclk() / apb_presc[ppre3 & 0x07U];
}

/*** Peripheral Clock Enable (H503 Bus Matrix) ***/
static void enable_dev_peripheral(const void *peripheral_base)
{
	if (peripheral_base == NULL) return;

	switch ((uint32_t)peripheral_base)
	{
		/* Core & System */
		case SBS_BASE:          SET_BIT(core_setup.rcc->APB3ENR,  RCC_APB3ENR_SBSEN);       break;
		case CRC_BASE:          SET_BIT(core_setup.rcc->AHB1ENR,  RCC_AHB1ENR_CRCEN);       break;
		/* GPIO (AHB2ENR) */
		case GPIOA_BASE:        SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_GPIOAEN);     break;
		case GPIOB_BASE:        SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_GPIOBEN);     break;
		case GPIOC_BASE:        SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_GPIOCEN);     break;
		case GPIOD_BASE:        SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_GPIODEN);     break;
		case GPIOH_BASE:        SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_GPIOHEN);     break;
		/* GPDMA (AHB1ENR) */
		case GPDMA1_BASE:       SET_BIT(core_setup.rcc->AHB1ENR,  RCC_AHB1ENR_GPDMA1EN);    break;
		case GPDMA2_BASE:       SET_BIT(core_setup.rcc->AHB1ENR,  RCC_AHB1ENR_GPDMA2EN);    break;
		/* Timers */
		case TIM1_BASE:         SET_BIT(core_setup.rcc->APB2ENR,  RCC_APB2ENR_TIM1EN);      break;
		case TIM2_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_TIM2EN);     break;
		case TIM3_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_TIM3EN);     break;
		case TIM6_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_TIM6EN);     break;
		case TIM7_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_TIM7EN);     break;
		case LPTIM1_BASE:       SET_BIT(core_setup.rcc->APB3ENR,  RCC_APB3ENR_LPTIM1EN);    break;
		case LPTIM2_BASE:       SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_LPTIM2EN);   break;
		/* USART / LPUART */
		case USART1_BASE:       SET_BIT(core_setup.rcc->APB2ENR,  RCC_APB2ENR_USART1EN);    break;
		case USART2_BASE:       SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_USART2EN);   break;
		case USART3_BASE:       SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_USART3EN);   break;
		case LPUART1_BASE:      SET_BIT(core_setup.rcc->APB3ENR,  RCC_APB3ENR_LPUART1EN);   break;
		/* I2C / I3C */
		case I2C1_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_I2C1EN);     break;
		case I2C2_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_I2C2EN);     break;
		case I3C1_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_I3C1EN);     break;
		case I3C2_BASE:         SET_BIT(core_setup.rcc->APB3ENR,  RCC_APB3ENR_I3C2EN);      break;
		/* SPI */
		case SPI1_BASE:         SET_BIT(core_setup.rcc->APB2ENR,  RCC_APB2ENR_SPI1EN);      break;
		case SPI2_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_SPI2EN);     break;
		case SPI3_BASE:         SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_SPI3EN);     break;
		/* Connectivity */
		case FDCAN1_BASE:       SET_BIT(core_setup.rcc->APB1HENR, RCC_APB1HENR_FDCANEN);    break;
		case CRS_BASE:          SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_CRSEN);      break;
		case USB_DRD_FS_BASE:   SET_BIT(core_setup.rcc->APB2ENR,  RCC_APB2ENR_USBFSEN);     break;
		/* Analog & RNG */
		case ADC1_BASE:         SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_ADCEN);       break;
		case DAC1_BASE:         SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_DAC1EN);      break;
		case COMP1_BASE:        SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_COMPEN);     break;
		case OPAMP1_BASE:       SET_BIT(core_setup.rcc->APB1LENR, RCC_APB1LENR_OPAMPEN);    break;
		case RNG_BASE:          SET_BIT(core_setup.rcc->AHB2ENR,  RCC_AHB2ENR_RNGEN);       break;
		default:                break;
	}
	__DSB();
}

