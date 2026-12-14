/******************************************************************************
    STM32GXXXUSART1.C
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G473 (sigleton model)
Date:     08/06/2026
*******************************************************************************/
#include "stm32gxxx_usart1.h"
#include <stdio.h>
#include <string.h>

/* Static private memory allocation buffers hidden from application workspace */
static uint8_t u1_rx_raw[USART1_RX_SIZE] = {0};
static uint8_t u1_tx_raw[USART1_TX_SIZE] = {0};

/*** USART1 PARAMETER ***/
static USART1_par par_setup = { // DEFAULT
	.rx_gpio = GPIOA,
	.tx_gpio = GPIOA,
	.rx_af = 7,
	.tx_af = 7,
	.rx_pin = 10,
	.tx_pin = 9,
	.rx_dma_ch = 24,
	.tx_dma_ch = 25,
	.usart_priority = 5,
	.dma_priority = 5,
	.wordlength     = 8,
	.stopbit        = 0,
	.samplingmode   = 16,
	.baudrate       = 38400,
	.rx_left 		= 0,
	.rx_read_index  = 0,
	.rx_write_index = 0,
	.rx_available   = 0,
	.rx_overflow    = 0,
	.tx_busy        = 0,
	.buff_rx        = u1_rx_raw,
	.buff_tx        = u1_tx_raw
};

static void impl_init(USART1_par* par);
static void default_usart1_idle_irq(void);
static void default_usart1_ore_irq(void);
static void default_usart1_dma_tx_irq(void);

/* ============================================================================
   DRIVER CODE IMPLEMENTATIONS
   ============================================================================ */
static inline uint16_t _rx_dma_write_snapshot(void) {
    return USART1_RX_SIZE - DMA1_Channel1->CNDTR;
}

/******/
void impl_set_wordlength(uint8_t wordlength) {
	volatile uint32_t* cr1_reg = &(USART1->CR1);
	// Setup Word Length (Split across CR1->M1 and CR1->M0)
	uint32_t m0_val = 0;
	uint32_t m1_val = 0;

	switch(wordlength) {
		case 7:  // 7-bit data
			m0_val = 0;
			m1_val = 1;
			par_setup.wordlength = 7;
			break;
		case 9:  // 9-bit data
			m0_val = 1;
			m1_val = 0;
			par_setup.wordlength = 9;
			break;
		case 8:  // 8-bit data (Default)
		default:
			m0_val = 0;
			m1_val = 0;
			par_setup.wordlength = 8;
			break;
	}
	exe()->write_field(cr1_reg, USART_CR1_M0_Msk, USART_CR1_M0_Pos, m0_val);
	exe()->write_field(cr1_reg, USART_CR1_M1_Msk, USART_CR1_M1_Pos, m1_val);
}

void impl_set_stopbit(uint8_t stopbit) {
	volatile uint32_t* cr2_reg = &(USART1->CR2);
	exe()->write_field(cr2_reg, USART_CR2_STOP_Msk, USART_CR2_STOP_Pos, stopbit);
	par_setup.stopbit = stopbit;
}

void impl_set_samplingmode(uint8_t samplingmode) {
	volatile uint32_t* cr1_reg = &(USART1->CR1);
	if(samplingmode == 8) {
	    exe()->write_field(cr1_reg, USART_CR1_OVER8_Msk, USART_CR1_OVER8_Pos, ONE);
	    par_setup.samplingmode = 8;
	} else {
		exe()->write_field(cr1_reg, USART_CR1_OVER8_Msk, USART_CR1_OVER8_Pos, ZERO);
		par_setup.samplingmode = 16;
	}
}

static uint8_t impl_get_samplingmode(void) {
	if(exe()->get_field(USART1->CR1, USART_CR1_OVER8_Msk, USART_CR1_OVER8_Pos)){
		return 8;
	} else {
		return 16;
	}
}

static void impl_set_baudrate(uint32_t baudrate) {
	uint32_t pclk = dev()->get->pclk2();
	uint32_t brr_calculated_val = ZERO;
	par_setup.baudrate = baudrate;
	// Calculate BRR using direct floor division (as expected by STM32 hardware)
	if (impl_get_samplingmode() == 8) {
		// Oversampling by 8
		// Hardware expects: (2 * pclk) / baudrate
		uint32_t usartdiv = (2 * pclk) / baudrate;
		// Shift logic to fit USARTDIV into BRR register fields when OVER8 = 1
		brr_calculated_val = (usartdiv & 0xFFF0) | ((usartdiv & 0x0007) >> 1);
	} else {
		// Oversampling by 16 (Standard Mode)
		brr_calculated_val = pclk / baudrate;
	}
	// Write calculated value to the USART1 BRR Register
	exe()->write_field(&(USART1->BRR), USART_BRR_BRR_Msk, USART_BRR_BRR_Pos, brr_calculated_val);
}

static void impl_start_rx(void) {
	par_setup.rx_read_index  = ZERO;
	par_setup.rx_write_index = ZERO;
    SET_BIT((DMA1_Channel1->CCR), DMA_CCR_EN);
}

static uint16_t impl_read(uint8_t *out) {
    if (exe()->isPtrNull(out)) return ZERO;

    par_setup.rx_write_index = _rx_dma_write_snapshot();

    if (par_setup.rx_read_index == par_setup.rx_write_index) {
        return ZERO;
    }

    *out = par_setup.buff_rx[par_setup.rx_read_index];
    uint16_t next = par_setup.rx_read_index + ONE;
    if (next >= USART1_RX_SIZE) {
        next = ZERO;
    }
    par_setup.rx_read_index = next;
    return ONE;
}

static char impl_read_char(void) {
	par_setup.rx_write_index = _rx_dma_write_snapshot();

    if (par_setup.rx_read_index == par_setup.rx_write_index) {
        return ZERO;
    }

    char tmp = par_setup.buff_rx[par_setup.rx_read_index];
    uint16_t next = par_setup.rx_read_index + 1;

    if (next >= USART1_RX_SIZE) {
        next = ZERO;
    }

    par_setup.rx_read_index = next;
    return tmp;
}

static uint16_t impl_read_str(char* str) {
    uint16_t i = 0;
    if (str) {
        char ch;
        while ((ch = impl_read_char())) {
            str[i] = ch;
            i++;
        }
        str[i] = ZERO;
    }
    return i;
}

static uint16_t impl_read_str_size(char* str, uint16_t max_len) {
    uint16_t i = 0;

    if (!str || max_len == ZERO) {
        return ZERO;
    }

    while (par_setup.rx_read_index != par_setup.rx_write_index && i < (max_len - ONE)) {
        str[i++] = impl_read_char();
    }

    str[i] = ZERO;
    return i;
}

static void impl_send(const uint8_t *data, uint16_t len) {
    if (exe()->isPtrNull((void*)data) || len == ZERO || len > USART1_TX_SIZE || par_setup.tx_busy) {
        return;
    }

    par_setup.tx_busy = ONE;
    memcpy(par_setup.buff_tx, data, len);

    CLEAR_BIT((DMA1_Channel2->CCR), DMA_CCR_EN);
    DMA1_Channel2->CMAR  = (uint32_t)par_setup.buff_tx;
    DMA1_Channel2->CNDTR = len;
    SET_BIT((DMA1_Channel2->CCR), DMA_CCR_EN); /* FIXED: This was commented out!*/
}

static uint8_t impl_tx_ready(void) {
    if (!(DMA1_Channel2->CCR & DMA_CCR_EN)) {
    	par_setup.tx_busy = ZERO;
    }
    return !par_setup.tx_busy;
}

/* ============================================================================
   MEMORY INSPECTION TRACKING HELPER UTILITIES
   ============================================================================ */
static uint16_t impl_get_rx_left(void) {
	par_setup.rx_left = DMA1_Channel1->CNDTR;
    return par_setup.rx_left;
}

static uint16_t impl_get_rx_read_index(void) {
    return par_setup.rx_read_index;
}

static inline uint16_t impl_get_rx_write_index(void) {
	par_setup.rx_write_index = _rx_dma_write_snapshot();
	return par_setup.rx_write_index;
}

static uint16_t impl_rx_available(void) {
	par_setup.rx_write_index = _rx_dma_write_snapshot();

    uint16_t available;

    if (par_setup.rx_write_index >= par_setup.rx_read_index) {
        available = par_setup.rx_write_index - par_setup.rx_read_index;
    } else {
        available = (USART1_RX_SIZE - par_setup.rx_read_index) + par_setup.rx_write_index;
    }

    // Determine the next position the DMA will write to
    uint16_t next_write = par_setup.rx_write_index + 1;
    if (next_write >= USART1_RX_SIZE) {
        next_write = ZERO;
    }

    // If the next hardware write point hits our read index, it's completely full
    if (next_write == par_setup.rx_read_index) {
    	par_setup.rx_overflow = ONE;
    }

    return available;
}

/* ============================================================================
   INTERRUPT VECTOR LAYER DRIVER CONNECTIONS
   ============================================================================ */
static void default_usart1_idle_irq(void) {
	USART1->ICR = USART_ICR_IDLECF;
	par_setup.rx_write_index = _rx_dma_write_snapshot();
	par_setup.rx_available = impl_rx_available();
}

static void default_usart1_ore_irq(void) {
	USART1->ICR = USART_ICR_ORECF;
}

static void default_usart1_dma_tx_irq(void) {
	// Clear the Channel 2 Transfer Complete flag using your native helper/register
	DMA1->IFCR = DMA_IFCR_CTCIF2;
	par_setup.tx_busy = ZERO; // Release the lock so next transfers can happen
}

/*** USART1 GET ***/
static USART1_get get_setup = {
	.wordlength = NULL,
	.stopbit = NULL,
	.samplingmode = impl_get_samplingmode,
	.baudrate = NULL
};

/*** USART1 SET ***/
static USART1_set set_setup = {
	.wordlength = impl_set_wordlength,
	.stopbit = impl_set_stopbit,
	.samplingmode = impl_set_samplingmode,
	.baudrate = impl_set_baudrate
};

/*** USART1 V-TABLE ***/
static USART1_run run_setup = {
	.init               = impl_init,
	.start_rx           = impl_start_rx,
	.read               = impl_read,
	.read_char          = impl_read_char,
	.read_str           = impl_read_str,
	.read_str_size      = impl_read_str_size,
	.send               = impl_send,
	.tx_ready           = impl_tx_ready,
	.get_rx_left        = impl_get_rx_left,
	.get_rx_read_index  = impl_get_rx_read_index,
	.get_rx_write_index = impl_get_rx_write_index,
	.rx_available       = impl_rx_available
};

/*** USART1 HANDLER ***/
static USART1_Handle handle_instance = {
		.reg = USART1,
		.par = &par_setup,
		.get = &get_setup,
		.set = &set_setup,
		.run = &run_setup
};

/*** USART1 ACCESSOR FUNCTION ***/
USART1_Handle* usart1(void) { return &handle_instance; }

/*** INIT ***/
static void impl_init(USART1_par* par) {
    // Gating Clocks via Native GPIO and Clock System tree APIs
	dev()->run->enable_peripheral(par->rx_gpio);
	dev()->run->enable_peripheral(par->tx_gpio);
    SET_BIT((RCC->AHB1ENR), RCC_AHB1ENR_DMA1EN | RCC_AHB1ENR_DMAMUX1EN);
    SET_BIT((RCC->APB2ENR), RCC_APB2ENR_USART1EN);

    // Configure Alternate Pin Functions using your tool functions (AF7 for USART1)
    gpio()->moder(par->tx_gpio, MODE_AF, par->tx_pin);  // PA9  -> TX Line
    gpio()->moder(par->rx_gpio, MODE_AF, par->rx_pin);  // PA10 -> RX Line
    gpio()->af(par->tx_gpio, 7, par->tx_pin);
    gpio()->af(par->rx_gpio, 7, par->rx_pin);

    gpio()->ospeed(par->tx_gpio, GPIO_SPEED_FREQ_VERY_HIGH, par->tx_pin);
    gpio()->ospeed(par->rx_gpio, GPIO_SPEED_FREQ_VERY_HIGH, par->rx_pin);

    gpio()->otype(par->tx_gpio, OUTPUT_PP, par->tx_pin);
    gpio()->otype(par->rx_gpio, OUTPUT_PP, par->rx_pin);

    gpio()->pupd(par->tx_gpio, GPIO_NOPULL, par->tx_pin);
    gpio()->pupd(par->rx_gpio, GPIO_PULLUP, par->rx_pin);

    // Routing Peripheral Signals into DMAMUX Matrices (Ch1=RX, Ch2=TX)
    exe()->write_field(&(DMAMUX1_Channel0->CCR), DMAMUX_CxCR_DMAREQ_ID_Msk, DMAMUX_CxCR_DMAREQ_ID_Pos, par->rx_dma_ch);
    exe()->write_field(&(DMAMUX1_Channel1->CCR), DMAMUX_CxCR_DMAREQ_ID_Msk, DMAMUX_CxCR_DMAREQ_ID_Pos, par->tx_dma_ch);

    // Configure DMA RX Channel (Circular mode)
    CLEAR_BIT((DMA1_Channel1->CCR), DMA_CCR_EN);
    DMA1_Channel1->CPAR  = (uint32_t)&(USART1->RDR);
    DMA1_Channel1->CMAR  = (uint32_t)par->buff_rx;
    DMA1_Channel1->CNDTR = USART1_RX_SIZE;
    SET_BIT((DMA1_Channel1->CCR), DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_PL_0);

    // Configure DMA TX Channel (Normal Single-Shot mode)
    CLEAR_BIT((DMA1_Channel2->CCR), DMA_CCR_EN);
    DMA1_Channel2->CPAR  = (uint32_t)&(USART1->TDR);
    SET_BIT((DMA1_Channel2->CCR), DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE);
    //SET_BIT((DMA1_Channel2->CCR), DMA_CCR_MINC | DMA_CCR_DIR);

    // Set USART registers using dynamic system clock reading helper
    CLEAR_BIT((USART1->CR1), USART_CR1_UE);

    impl_set_baudrate(par->baudrate);

    SET_BIT((USART1->CR1), USART_CR1_TE | USART_CR1_RE | USART_CR1_IDLEIE);
    SET_BIT((USART1->CR3), USART_CR3_DMAT | USART_CR3_DMAR);
    SET_BIT((USART1->CR1), USART_CR1_UE);

    // Core NVIC Interrupt Vectors Configurations
    NVIC_SetPriority(USART1_IRQn, par->usart_priority);
    NVIC_EnableIRQ(USART1_IRQn);
    NVIC_SetPriority(DMA1_Channel2_IRQn, par->dma_priority);
    NVIC_EnableIRQ(DMA1_Channel2_IRQn);

    irq()->uart->usart1->idle = default_usart1_idle_irq;
    irq()->uart->usart1->ore = default_usart1_ore_irq;
    irq()->dma->dma1->ch2->tc = default_usart1_dma_tx_irq;

}

/*** EOF ***/

