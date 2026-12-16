/******************************************************************************
	BT HC05 / BT05 DRIVER (Integrated with stm32g473vet6 HAL & IRQ Manager)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G473VET6 (USART2: PA2 TX / PA3 RX, AF7)
*******************************************************************************/
#ifndef _BT_HC05_H_
	#define _BT_HC05_H_

#include <stdint.h>
#include <stddef.h>
#include "stm32g473vet6.h"

#define HC05_RX_BUFFER_SIZE 128
#define HC05_TX_BUFFER_SIZE 128

/* Default Pin & AF Mapping for USART2 on STM32G473VET6 */
#define HC05_DEFAULT_TX_PIN     2U      // PA2
#define HC05_DEFAULT_RX_PIN     3U      // PA3
#define HC05_DEFAULT_TX_AF      7U      // AF7 = USART2_TX
#define HC05_DEFAULT_RX_AF      7U      // AF7 = USART2_RX
#define HC05_DEFAULT_STATE_PIN  0xFF    // Unused by default
#define HC05_DEFAULT_EN_PIN     0xFF    // Unused by default
#define HC05_DEFAULT_IRQ_PRIO   2U

/* Forward declarations */
typedef struct HC05_par     HC05_par;
typedef struct HC05_run     HC05_run;
typedef struct HC05_Handler HC05_Handler;

struct HC05_par {
	/* Hardware Peripheral Pointers */
	GPIO_TypeDef  *usart_gpio;
	GPIO_TypeDef  *ctrl_gpio;
	USART_TypeDef *usart;
	IRQn_Type      irqn;

	/* Hardware Pin & Clock Parameters */
	uint8_t  tx_pin;
	uint8_t  rx_pin;
	uint8_t  tx_af;
	uint8_t  rx_af;
	uint8_t  state_pin;
	uint8_t  en_pin;
	uint32_t baudrate;
	uint32_t pclk_hz;
	uint8_t  nvic_priority;
};

struct HC05_run {
	uint8_t     (*send)(HC05_par *par, const char *str);
	uint8_t     (*send_at)(HC05_par *par, uint8_t cmd_id);
	uint8_t     (*set_name)(HC05_par *par, const char *name);
	uint8_t     (*set_pin)(HC05_par *par, uint32_t pin);
	uint8_t     (*set_baud)(HC05_par *par, uint32_t baud);
	uint8_t     (*set_role)(HC05_par *par, uint8_t role);
	const char* (*read)(void);
	const char* (*last_tx)(void);
	uint8_t     (*available)(void);
	uint8_t     (*is_busy)(void);
	void        (*clear_rx)(void);
};

struct HC05_Handler {
	HC05_par               par;
	const HC05_run * const run;
};

/*** Initializer ***/
HC05_Handler HC05_enable(uint32_t baudrate);

#endif

/*** EOF ***/

