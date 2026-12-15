/**********************************************************************
stm32g4_dev.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4 Family
**********************************************************************/
#include "stm32g4_dev.h"

/*** Hardware Peripheral Blocks (Flash-resident) ***/
static DEV_core core_setup = {
	.nvic      = NVIC,
	.scb       = SCB,
	.systick   = SysTick,
	.dwt       = DWT,
	.itm       = ITM,
	.tpi       = TPI,
	.mpu       = MPU,
	.coredebug = CoreDebug,
	.rcc       = RCC,
	.flash     = FLASH,
	.pwr       = PWR,
	.syscfg    = SYSCFG,
	.exti      = EXTI,
	.crc       = CRC,
	.iwdg      = IWDG,
	.wwdg      = WWDG
};

static DEV_gpio gpio_setup = {
	.a = GPIOA,
	.b = GPIOB,
	.c = GPIOC,
	#ifdef GPIOD
	.d = GPIOD,
	#endif
	#ifdef GPIOE
	.e = GPIOE,
	#endif
	#ifdef GPIOF
	.f = GPIOF,
	#endif
	#ifdef GPIOG
	.g = GPIOG,
	#endif
};

static DEV_dma dma_setup = {
	.dma1        = DMA1,
	.dma1_ch1    = DMA1_Channel1,
	.dma1_ch2    = DMA1_Channel2,
	.dma1_ch3    = DMA1_Channel3,
	.dma1_ch4    = DMA1_Channel4,
	.dma1_ch5    = DMA1_Channel5,
	.dma1_ch6    = DMA1_Channel6,
	#ifdef DMA1_Channel7
	.dma1_ch7    = DMA1_Channel7,
	#endif
	#ifdef DMA1_Channel8
	.dma1_ch8    = DMA1_Channel8,
	#endif

	#ifdef DMA2
	.dma2        = DMA2,
	.dma2_ch1    = DMA2_Channel1,
	.dma2_ch2    = DMA2_Channel2,
	.dma2_ch3    = DMA2_Channel3,
	.dma2_ch4    = DMA2_Channel4,
	.dma2_ch5    = DMA2_Channel5,
	.dma2_ch6    = DMA2_Channel6,
	#ifdef DMA2_Channel7
	.dma2_ch7    = DMA2_Channel7,
	#endif
	#ifdef DMA2_Channel8
	.dma2_ch8    = DMA2_Channel8,
	#endif
	#endif

	.dmamux1     = DMAMUX1,
	.dmamux1_ch0 = DMAMUX1_Channel0,
	.dmamux1_ch1 = DMAMUX1_Channel1,
	.dmamux1_ch2 = DMAMUX1_Channel2,
	.dmamux1_ch3 = DMAMUX1_Channel3,
	.dmamux1_ch4 = DMAMUX1_Channel4,
	.dmamux1_ch5 = DMAMUX1_Channel5,
	.dmamux1_ch6 = DMAMUX1_Channel6,
	.dmamux1_ch7 = DMAMUX1_Channel7,
	.dmamux_rg0  = DMAMUX1_RequestGenerator0
};

static DEV_tim tim_setup = {
	.tim1   = TIM1,
	#ifdef TIM8
	.tim8   = TIM8,
	#endif
	#ifdef TIM20
	.tim20  = TIM20,
	#endif
	.tim2   = TIM2,
	.tim3   = TIM3,
	#ifdef TIM4
	.tim4   = TIM4,
	#endif
	#ifdef TIM5
	.tim5   = TIM5,
	#endif
	.tim6   = TIM6,
	.tim7   = TIM7,
	.tim15  = TIM15,
	.tim16  = TIM16,
	.tim17  = TIM17,
	.lptim1 = LPTIM1
};

static DEV_usart usart_setup = {
	.usart1  = USART1,
	.usart2  = USART2,
	#ifdef USART3
	.usart3  = USART3,
	#endif
	#ifdef UART4
	.uart4   = UART4,
	#endif
	#ifdef UART5
	.uart5   = UART5,
	#endif
	.lpuart1 = LPUART1
};

static DEV_spi spi_setup = {
	.spi1 = SPI1,
	.spi2 = SPI2,
	#ifdef SPI3
	.spi3 = SPI3,
	#endif
	#ifdef SPI4
	.spi4 = SPI4,
	#endif
};

static DEV_i2c i2c_setup = {
	.i2c1 = I2C1,
	.i2c2 = I2C2,
	#ifdef I2C3
	.i2c3 = I2C3,
	#endif
	#ifdef I2C4
	.i2c4 = I2C4,
	#endif
};

static DEV_adc adc_setup = {
	.adc1          = ADC1,
	#ifdef ADC2
	.adc2          = ADC2,
	#endif
	#ifdef ADC3
	.adc3          = ADC3,
	#endif
	#ifdef ADC4
	.adc4          = ADC4,
	#endif
	#ifdef ADC5
	.adc5          = ADC5,
	#endif
	.adc12_common  = ADC12_COMMON,
	#ifdef ADC345_COMMON
	.adc345_common = ADC345_COMMON,
	#endif
};

static DEV_dac dac_setup = {
	.dac1  = DAC1,
	#ifdef DAC2
	.dac2  = DAC2,
	#endif
	#ifdef DAC3
	.dac3  = DAC3,
	#endif
	#ifdef DAC4
	.dac4  = DAC4,
	#endif
	.comp1 = COMP1,
	.opamp = OPAMP
};

static DEV_math math_setup = {
	.cordic = CORDIC,
	.fmac   = FMAC
};

static DEV_ext ext_setup = {
	#ifdef FDCAN1
	.fdcan1 = FDCAN1,
	#endif
	#ifdef FDCAN2
	.fdcan2 = FDCAN2,
	#endif
	#ifdef FDCAN3
	.fdcan3 = FDCAN3,
	#endif
	#ifdef USB
	.usb    = USB,
	#endif
	.crs    = CRS,
	#ifdef RNG
	.rng    = RNG,
	#endif
	#ifdef SAI1
	.sai1   = SAI1,
	#endif
	#ifdef QUADSPI
	.qspi   = QUADSPI,
	#endif
	#ifdef FMC_Bank1_R_BASE
	.fmc    = FMC_Bank1_R
	#endif
};

/*** Clock Tree Inspection ***/
static inline uint32_t get_pll_source(void)
{
	uint32_t src = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLSRC_Msk, RCC_PLLCFGR_PLLSRC_Pos);
	return (src == 3U) ? HSE_VALUE : HSI_VALUE;
}

static inline uint8_t get_pllm(void)
{
	uint32_t m = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLM_Msk, RCC_PLLCFGR_PLLM_Pos);
	return (uint8_t)(m + 1U);
}

static inline uint16_t get_plln(void)
{
	return (uint16_t)exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, RCC_PLLCFGR_PLLN_Pos);
}

static inline uint8_t get_pllp(void)
{
	uint32_t p = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLP_Msk, RCC_PLLCFGR_PLLP_Pos);
	if (p < 2U) return 0;
	return (uint8_t)p;
}

static inline uint8_t get_pllq(void)
{
	uint32_t q = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLQ_Msk, RCC_PLLCFGR_PLLQ_Pos);
	return (uint8_t)((q + 1U) * 2U);
}

static inline uint8_t get_pllr(void)
{
	uint32_t r = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLR_Msk, RCC_PLLCFGR_PLLR_Pos);
	return (uint8_t)((r + 1U) * 2U);
}

static inline uint32_t get_pll_vco_in(void)
{
	uint32_t m = get_pllm();
	if (m == 0U) return 0;
	return get_pll_source() / m;
}

static inline uint32_t get_pll_vco_out(void)
{
	return get_pll_vco_in() * get_plln();
}

static inline uint32_t get_pllclk(void)
{
	uint32_t divisor = get_pllr();
	if (divisor == 0U) return 0;
	return get_pll_vco_out() / divisor;
}

static inline uint32_t get_sysclk(void)
{
	uint32_t sws = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_SWS_Msk, RCC_CFGR_SWS_Pos);
	switch (sws)
	{
		case 1:  return HSI_VALUE;
		case 2:  return HSE_VALUE;
		case 3:  return get_pllclk();
		default: return HSI_VALUE;
	}
}

static inline uint32_t get_hclk(void)
{
	static const uint16_t ahb_presc_table[16] =
	{
		1, 1, 1, 1, 1, 1, 1, 1,
		2, 4, 8, 16, 64, 128, 256, 512
	};
	uint32_t hpre = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_HPRE_Msk, RCC_CFGR_HPRE_Pos);
	return get_sysclk() / ahb_presc_table[hpre & 0x0FU];
}

static uint8_t get_systickpre(void)
{
	uint32_t value = exe()->get_field(core_setup.systick->CTRL, SysTick_CTRL_CLKSOURCE_Msk, SysTick_CTRL_CLKSOURCE_Pos);
	return value ? 1U : 8U;
}

static uint32_t get_systickclk(void)
{
	return get_hclk() / get_systickpre();
}

static inline uint32_t get_pclk1(void)
{
	static const uint8_t apb_presc[8] = {1, 1, 1, 1, 2, 4, 8, 16};
	uint32_t ppre1 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE1_Msk, RCC_CFGR_PPRE1_Pos);
	return get_hclk() / apb_presc[ppre1 & 0x07U];
}

static inline uint32_t get_pclk2(void)
{
	static const uint8_t apb_presc[8] = {1, 1, 1, 1, 2, 4, 8, 16};
	uint32_t ppre2 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE2_Msk, RCC_CFGR_PPRE2_Pos);
	return get_hclk() / apb_presc[ppre2 & 0x07U];
}

static inline uint32_t get_timclk1(void)
{
	uint32_t ppre1 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE1_Msk, RCC_CFGR_PPRE1_Pos);
	uint32_t pclk1 = get_pclk1();
	uint32_t apb_div = ((ppre1 & 0x04U) == 0U) ? 1U : 2U;
	return pclk1 * apb_div;
}

static inline uint32_t get_timclk2(void)
{
	uint32_t ppre2 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE2_Msk, RCC_CFGR_PPRE2_Pos);
	uint32_t pclk2 = get_pclk2();
	uint32_t apb_div = ((ppre2 & 0x04U) == 0U) ? 1U : 2U;
	return pclk2 * apb_div;
}

static uint32_t get_adc12_hclk(void)
{
	return get_hclk();
}

static inline uint32_t _get_adc12_sel(void)
{
	return exe()->get_field(core_setup.rcc->CCIPR, RCC_CCIPR_ADC12SEL_Msk, RCC_CCIPR_ADC12SEL_Pos);
}

static uint32_t get_adc12_ker_ck_input(void)
{
	switch (_get_adc12_sel())
	{
		case 0:
		return get_sysclk();
		case 1:
		{
			uint32_t pllp = get_pllp();
			if (pllp == 0U) return 0;
			return get_pll_vco_out() / pllp;
		}
		default:
		return 0;
	}
}

static uint32_t get_adc12_ker_ck(void)
{
	uint32_t input = get_adc12_ker_ck_input();
	if (input == 0U) return 0;

	uint32_t ckmode = exe()->get_field(adc_setup.adc12_common->CCR, ADC_CCR_CKMODE_Msk, ADC_CCR_CKMODE_Pos);
	if (ckmode == 0U)
	{
		static const uint16_t adc_presc_table[16] = {
			1, 2, 4, 6, 8, 10, 12, 16, 32, 64, 128, 256, 256, 256, 256, 256
		};
		uint32_t presc = exe()->get_field(adc_setup.adc12_common->CCR, ADC_CCR_PRESC_Msk, ADC_CCR_PRESC_Pos);
		return input / adc_presc_table[presc & 0x0FU];
	}
	return input;
}

static uint32_t get_freq_adc12(void)
{
	uint32_t hclk = get_hclk();
	uint32_t ckmode = exe()->get_field(adc_setup.adc12_common->CCR, ADC_CCR_CKMODE_Msk, ADC_CCR_CKMODE_Pos);
	switch (ckmode)
	{
		case 0:  return get_adc12_ker_ck();
		case 1:  return hclk;
		case 2:  return hclk / 2U;
		case 3:  return hclk / 4U;
		default: return 0;
	}
}

/*** Enable / Disable Services ***/
static void enable_dev_fpu(void)
{
	#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
	core_setup.scb->CPACR |= ((3UL << 10 * 2) | (3UL << 11 * 2));
	#endif
}

static void disable_dev_fpu(void)
{
	core_setup.scb->CPACR &= ~((3UL << 10 * 2) | (3UL << 11 * 2));
}

static void enable_dev_battery_charging(void)
{
	SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_PWREN);
	volatile uint32_t tmpreg = core_setup.rcc->APB1ENR1 & RCC_APB1ENR1_PWREN;
	(void)tmpreg;
	SET_BIT(core_setup.pwr->CR4, PWR_CR4_VBRS);
	SET_BIT(core_setup.pwr->CR4, PWR_CR4_VBE);
	(void)core_setup.pwr->CR4;
}

static void disable_dev_battery_charging(void)
{
	CLEAR_BIT(core_setup.pwr->CR4, PWR_CR4_VBE | PWR_CR4_VBRS);
}

static void enable_dev_peripheral(const void *peripheral_base)
{
	if (peripheral_base == NULL) return;

	switch ((uint32_t)peripheral_base)
	{
		/* Core & Analog Routing */
		case SYSCFG_BASE:
		case COMP1_BASE:
		case OPAMP_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN);     break;
		case FLASH_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_FLASHEN);      break;
		case PWR_BASE:          SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_PWREN);      break;
		/* GPIO Subsystems */
		case GPIOA_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOAEN);      break;
		case GPIOB_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOBEN);      break;
		case GPIOC_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOCEN);      break;
		case GPIOD_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIODEN);      break;
		case GPIOE_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOEEN);      break;
		case GPIOF_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOFEN);      break;
		case GPIOG_BASE:        SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOGEN);      break;
		/* Core AHB1 Engines */
		case DMA1_BASE:         SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);       break;
		case DMA2_BASE:         SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);       break;
		case DMAMUX1_BASE:      SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMAMUX1EN);    break;
		case CORDIC_BASE:       SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CORDICEN);     break;
		case FMAC_BASE:         SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_FMACEN);       break;
		case CRC_BASE:          SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);        break;
		/* Storage Bus Subsystems */
		case QSPI_BASE:         SET_BIT(core_setup.rcc->AHB3ENR, RCC_AHB3ENR_QSPIEN);       break;
		case FMC_Bank1_R_BASE:  SET_BIT(core_setup.rcc->AHB3ENR, RCC_AHB3ENR_FMCEN);        break;
		/* APB2 High Performance Timers */
		case TIM1_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);       break;
		case TIM8_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM8EN);       break;
		case TIM15_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM15EN);      break;
		case TIM16_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM16EN);      break;
		case TIM17_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM17EN);      break;
		case TIM20_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM20EN);      break;
		/* APB1 Standard Timers */
		case TIM2_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM2EN);     break;
		case TIM3_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM3EN);     break;
		case TIM4_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM4EN);     break;
		case TIM5_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM5EN);     break;
		case TIM6_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM6EN);     break;
		case TIM7_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM7EN);     break;
		case LPTIM1_BASE:       SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_LPTIM1EN);   break;
		/* Communications Lines Matrix */
		case USART1_BASE:       SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN);     break;
		case USART2_BASE:       SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USART2EN);   break;
		case USART3_BASE:       SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USART3EN);   break;
		case UART4_BASE:        SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_UART4EN);    break;
		case UART5_BASE:        SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_UART5EN);    break;
		case LPUART1_BASE:      SET_BIT(core_setup.rcc->APB1ENR2, RCC_APB1ENR2_LPUART1EN);  break;
		/* I2C Direct Blocks */
		case I2C1_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C1EN);     break;
		case I2C2_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C2EN);     break;
		case I2C3_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C3EN);     break;
		case I2C4_BASE:         SET_BIT(core_setup.rcc->APB1ENR2, RCC_APB1ENR2_I2C4EN);     break;
		/* SPI Standard Buses */
		case SPI1_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);       break;
		case SPI2_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_SPI2EN);     break;
		case SPI3_BASE:         SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_SPI3EN);     break;
		case SPI4_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);       break;
		/* Interconnectivity Channels */
		case FDCAN1_BASE:
		#ifdef FDCAN2_BASE
		case FDCAN2_BASE:
		#endif
		#ifdef FDCAN3_BASE
		case FDCAN3_BASE:
		#endif
		                        SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_FDCANEN);    break;
		case CRS_BASE:          SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_CRSEN);      break;
		case USB_BASE:          SET_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USBEN);      break;
		/* Analog Converters Base Elements */
		case ADC1_BASE:
		case ADC2_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_ADC12EN);      break;
		case ADC3_BASE:
		case ADC4_BASE:
		case ADC5_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_ADC345EN);     break;
		case DAC1_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC1EN);       break;
		case DAC2_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC2EN);       break;
		case DAC3_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC3EN);       break;
		case DAC4_BASE:         SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC4EN);       break;
		case RNG_BASE:          SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_RNGEN);        break;
		default:                break;
	}
	__DSB();
	volatile uint32_t dummy = core_setup.rcc->APB1ENR1;
	(void)dummy;
}
static void disable_dev_peripheral(const void *peripheral_base)
{
	if (peripheral_base == NULL) return;
	switch ((uint32_t)peripheral_base)
	{
		/* Core & Analog Routing */
		case SYSCFG_BASE:
		case COMP1_BASE:
		case OPAMP_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN);   break;
		case FLASH_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_FLASHEN);    break;
		case PWR_BASE:          CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_PWREN);    break;
		/* GPIO Subsystems */
		case GPIOA_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOAEN);    break;
		case GPIOB_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOBEN);    break;
		case GPIOC_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOCEN);    break;
		case GPIOD_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIODEN);    break;
		case GPIOE_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOEEN);    break;
		case GPIOF_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOFEN);    break;
		case GPIOG_BASE:        CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_GPIOGEN);    break;
		/* Core AHB1 Engines */
		case DMA1_BASE:         CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);     break;
		case DMA2_BASE:         CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);     break;
		case DMAMUX1_BASE:      CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMAMUX1EN);  break;
		case CORDIC_BASE:       CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CORDICEN);   break;
		case FMAC_BASE:         CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_FMACEN);     break;
		case CRC_BASE:          CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);      break;
		/* Storage Bus Subsystems */
		case QSPI_BASE:         CLEAR_BIT(core_setup.rcc->AHB3ENR, RCC_AHB3ENR_QSPIEN);     break;
		case FMC_Bank1_R_BASE:  CLEAR_BIT(core_setup.rcc->AHB3ENR, RCC_AHB3ENR_FMCEN);      break;
		/* APB2 High Performance Timers */
		case TIM1_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);     break;
		case TIM8_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM8EN);     break;
		case TIM15_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM15EN);    break;
		case TIM16_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM16EN);    break;
		case TIM17_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM17EN);    break;
		case TIM20_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM20EN);    break;
		/* APB1 Standard Timers */
		case TIM2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM2EN);   break;
		case TIM3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM3EN);   break;
		case TIM4_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM4EN);   break;
		case TIM5_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM5EN);   break;
		case TIM6_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM6EN);   break;
		case TIM7_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_TIM7EN);   break;
		case LPTIM1_BASE:       CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_LPTIM1EN); break;
		/* Communications Lines Matrix */
		case USART1_BASE:       CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN);   break;
		case USART2_BASE:       CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USART2EN); break;
		case USART3_BASE:       CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USART3EN); break;
		case UART4_BASE:        CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_UART4EN);  break;
		case UART5_BASE:        CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_UART5EN);  break;
		case LPUART1_BASE:      CLEAR_BIT(core_setup.rcc->APB1ENR2, RCC_APB1ENR2_LPUART1EN);break;
		/* I2C Direct Blocks */
		case I2C1_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C1EN);   break;
		case I2C2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C2EN);   break;
		case I2C3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_I2C3EN);   break;
		case I2C4_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR2, RCC_APB1ENR2_I2C4EN);   break;
		/* SPI Standard Buses */
		case SPI1_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);     break;
		case SPI2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_SPI2EN);   break;
		case SPI3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_SPI3EN);   break;
		case SPI4_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);     break;
		/* Interconnectivity Channels */
		case FDCAN1_BASE:
		#ifdef FDCAN2_BASE
		case FDCAN2_BASE:
		#endif
		#ifdef FDCAN3_BASE
		case FDCAN3_BASE:
		#endif
		                        CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_FDCANEN);  break;
		case CRS_BASE:          CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_CRSEN);    break;
		case USB_BASE:          CLEAR_BIT(core_setup.rcc->APB1ENR1, RCC_APB1ENR1_USBEN);    break;
		/* Analog Converters Base Elements */
		case ADC1_BASE:
		case ADC2_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_ADC12EN);    break;
		case ADC3_BASE:
		case ADC4_BASE:
		case ADC5_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_ADC345EN);   break;
		case DAC1_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC1EN);     break;
		case DAC2_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC2EN);     break;
		case DAC3_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC3EN);     break;
		case DAC4_BASE:         CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_DAC4EN);     break;
		case RNG_BASE:          CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_RNGEN);      break;
		default:                break;
	}
	__DSB();
}
/*** V-Tables ***/
static DEV_get get_setup = {
	.pll_source         = get_pll_source,
	.pllm               = get_pllm,
	.plln               = get_plln,
	.pllp               = get_pllp,
	.pllq               = get_pllq,
	.pllr               = get_pllr,
	.pll_vco_in         = get_pll_vco_in,
	.pll_vco_out        = get_pll_vco_out,
	.pllclk             = get_pllclk,
	.sysclk             = get_sysclk,
	.hclk               = get_hclk,
	.systickclk         = get_systickclk,
	.pclk1              = get_pclk1,
	.pclk2              = get_pclk2,
	.timclk1            = get_timclk1,
	.timclk2            = get_timclk2,
	.adc12_hclk         = get_adc12_hclk,
	.adc12_ker_ck_input = get_adc12_ker_ck_input,
	.adc12_ker_ck       = get_adc12_ker_ck,
	.freq_adc12         = get_freq_adc12
};
static DEV_run run_setup = {
	.enable_fpu               = enable_dev_fpu,
	.disable_fpu              = disable_dev_fpu,
	.enable_battery_charging  = enable_dev_battery_charging,
	.disable_battery_charging = disable_dev_battery_charging,
	.enable_peripheral        = enable_dev_peripheral,
	.disable_peripheral       = disable_dev_peripheral,
	.enable_irq               = __NVIC_EnableIRQ,
	.disable_irq              = __NVIC_DisableIRQ,
	.irq_setpriority          = __NVIC_SetPriority
};
/*** DEV HANDLER ***/
static STM32_DEVICE device = {
	.core   = &core_setup,
	.gpio   = &gpio_setup,
	.dma    = &dma_setup,
	.tim    = &tim_setup,
	.usart  = &usart_setup,
	.spi    = &spi_setup,
	.i2c    = &i2c_setup,
	.adc    = &adc_setup,
	.dac    = &dac_setup,
	.math   = &math_setup,
	.ext    = &ext_setup,
	.get    = &get_setup,
	.run    = &run_setup
};
/*** DEV ACCESSOR FUNCTION **/

STM32_DEVICE* dev(void) { return &device; }
/*** EOF ***/

