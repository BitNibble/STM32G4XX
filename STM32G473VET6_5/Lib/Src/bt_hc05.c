/******************************************************************************
BT HC05 / BT05 DRIVER (Integrated with stm32g473vet6 HAL & IRQ Manager)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G473VET6 (USART2: PA2 TX / PA3 RX, AF7)
*******************************************************************************/
#include "bt_hc05.h"
#include <stdio.h>
#include <string.h>

/*** Static Buffers (Always hold last null-terminated RX & TX strings) ***/
static volatile char HC05_receive[HC05_RX_BUFFER_SIZE]  = {0};
static volatile char HC05_transmit[HC05_TX_BUFFER_SIZE] = {0};

/*** Static ISR State ***/
static volatile uint16_t rx_idx      = 0;
static volatile uint8_t  rx_complete = 1;
static volatile uint8_t  rx_new_flag = 0;
static volatile uint16_t tx_idx      = 0;
static volatile uint8_t  tx_busy     = 0;

/******************************************************************************/
/***************** Internal AT Command Helpers (from BT_Commands) *************/
/******************************************************************************/
static const char* BT_AT_Test(void)            { return "AT\r\n"; }
static const char* BT_AT_GetVersion(void)      { return "AT+VERSION\r\n"; }
static const char* BT_AT_GetName(void)         { return "AT+NAME\r\n"; }
static const char* BT_AT_GetPin(void)          { return "AT+PIN\r\n"; }
static const char* BT_AT_GetStat(void)         { return "AT+GETSTAT\r\n"; }
static const char* BT_AT_GetRole(void)         { return "AT+ROLE\r\n"; }
static const char* BT_AT_GetAdvi(void)         { return "AT+ADVI\r\n"; }
static const char* BT_AT_GetType(void)         { return "AT+TYPE\r\n"; }
static const char* BT_AT_GetBaud(void)         { return "AT+BAUD\r\n"; }
static const char* BT_AT_GetLaddr(void)        { return "AT+LADDR\r\n"; }
static const char* BT_AT_GetUuid(void)         { return "AT+UUID\r\n"; }
static const char* BT_AT_GetChar(void)         { return "AT+CHAR\r\n"; }
static const char* BT_AT_GetTest(void)         { return "AT+GMR\r\n"; }
static const char* BT_AT_EnterSleep(void)      { return "AT+SLEEP\r\n"; }
static const char* BT_AT_Reset(void)           { return "AT+RESET\r\n"; }
static const char* BT_AT_RestoreDefaults(void) { return "AT+ORGL\r\n"; }
static const char* BT_AT_Disconnect(void)      { return "AT+DISC\r\n"; }
static const char* BT_AT_GetHelp(void)         { return "AT+HELP\r\n"; }

static uint8_t BT_AT_FormatName(char *out_buf, size_t max_len, const char *name) {
	if (exe()->isPtrNull(name)) return 0;
	size_t length = strlen(name);
	if (length > 0 && length < 13) {
		snprintf(out_buf, max_len, "AT+NAME=%s\r\n", name);
		return 1;
	}
	return 0;
}

uint8_t BT_AT_FormatPin_V1(char *out_buf, size_t max_len, uint32_t pin) {
	if (pin < 1000000UL) {
		snprintf(out_buf, max_len, "AT+PIN%06lu\r\n", (unsigned long)pin);
		return 1;
	}
	return 0;
}

static uint8_t BT_AT_FormatPin(char *out_buf, size_t max_len, uint32_t pin) {
	if (pin < 10000UL) { // Standard 4-digit PIN (0000 - 9999)
		snprintf(out_buf, max_len, "AT+PSWD=\"%04lu\"\r\n", (unsigned long)pin);
		return 1;
	}
	return 0;
}


static const char* BT_AT_SetRole(uint8_t role) {
	static const char* rolenum[] = {
		"AT+ROLE0\r\n", "AT+ROLE1\r\n", "AT+ROLE2\r\n", "AT+ROLE3\r\n", "AT+ROLE4\r\n"
	};
	return (role <= 4) ? rolenum[role] : rolenum[0];
}

static const char* BT_AT_SetBaud(uint32_t baud) {
	switch (baud) {
		case 1200:   return "AT+BAUD1\r\n";
		case 2400:   return "AT+BAUD2\r\n";
		case 4800:   return "AT+BAUD3\r\n";
		case 9600:   return "AT+BAUD4\r\n";
		case 19200:  return "AT+BAUD5\r\n";
		case 38400:  return "AT+BAUD6\r\n";
		case 57600:  return "AT+BAUD7\r\n";
		case 115200: return "AT+BAUD8\r\n";
		default:     return "AT+BAUD4\r\n";
	}
}

static const char* BT_AT_Run(uint8_t inquiry) {
	switch (inquiry) {
		case 1:  return BT_AT_GetVersion();
		case 2:  return BT_AT_GetName();
		case 3:  return BT_AT_GetPin();
		case 4:  return BT_AT_GetStat();
		case 5:  return BT_AT_GetRole();
		case 6:  return BT_AT_GetAdvi();
		case 7:  return BT_AT_GetType();
		case 8:  return BT_AT_GetBaud();
		case 9:  return BT_AT_GetLaddr();
		case 10: return BT_AT_GetUuid();
		case 11: return BT_AT_GetChar();
		case 12: return BT_AT_Test();
		case 13: return BT_AT_GetTest();
		case 14: return BT_AT_Reset();
		case 15: return BT_AT_Disconnect();
		case 16: return BT_AT_EnterSleep();
		case 17: return BT_AT_RestoreDefaults();
		case 18: return BT_AT_GetHelp();
		default: return BT_AT_Test();
	}
}

/******************************************************************************/
/************* USART2 IRQ Callbacks (Plugged into irq()->uart->usart2) ********/
/******************************************************************************/
void hc05_usart2_rxne_V1(void) {
	char c = (char)(READ_REG(dev()->usart->usart2->RDR) & 0xFFU);

	if (rx_complete) {
		rx_idx      = 0;
		rx_complete = 0;
	}

	if (rx_idx < (HC05_RX_BUFFER_SIZE - 1)) {
		HC05_receive[rx_idx++] = c;
		HC05_receive[rx_idx]   = '\0';
	}

	if (c == '\n') {
		rx_complete = 1;
		rx_new_flag = 1;
	}
}

static void hc05_usart2_rxne(void) {
	char c = (char)(READ_REG(dev()->usart->usart2->RDR) & 0xFFU);

	if (c == '\r') {
		return;
	}

	if (c == '\n') {
		if (!rx_complete && rx_idx > 0) {
			HC05_receive[rx_idx] = '\0';
			rx_complete          = 1;
			rx_new_flag          = 1;
		}
		return;
	}

	if (rx_complete) {
		memset((void*)HC05_receive, 0, HC05_RX_BUFFER_SIZE);
		rx_idx      = 0;
		rx_complete = 0;
	}

	if (rx_idx < (HC05_RX_BUFFER_SIZE - 1)) {
		HC05_receive[rx_idx++] = c;
		HC05_receive[rx_idx]   = '\0';
	}
}

static void hc05_usart2_idle(void) {
	if (!rx_complete && rx_idx > 0) {
		HC05_receive[rx_idx] = '\0';
		rx_complete          = 1;
		rx_new_flag          = 1;
	}
}

static void hc05_usart2_txe(void) {
	USART_TypeDef *usart = dev()->usart->usart2;
	char c = HC05_transmit[tx_idx];

	if (c != '\0') {
		WRITE_REG(usart->TDR, (uint8_t)c);
		tx_idx++;
		} else {
		CLEAR_BIT(usart->CR1, USART_CR1_TXEIE_TXFNFIE);
		SET_BIT(usart->CR1, USART_CR1_TCIE);
	}
}

static void hc05_usart2_tc(void) {
	CLEAR_BIT(dev()->usart->usart2->CR1, USART_CR1_TCIE);
	tx_busy = 0;
}

/******************************************************************************/
/************************** HC05_run Implementations **************************/
/******************************************************************************/
static uint8_t hc05_send(HC05_par *par, const char *str) {
	if (exe()->isPtrNull(par) || exe()->isPtrNull(par->usart) || exe()->isCharPtrFlush(str) || tx_busy) {
		return 0;
	}

	size_t i = 0;
	while (str[i] != '\0' && i < (HC05_TX_BUFFER_SIZE - 1)) {
		HC05_transmit[i] = str[i];
		i++;
	}
	HC05_transmit[i] = '\0';

	tx_idx  = 0;
	tx_busy = 1;

	SET_BIT(par->usart->CR1, USART_CR1_TXEIE_TXFNFIE);
	return 1;
}

static uint8_t hc05_send_at(HC05_par *par, uint8_t cmd_id) {
	return hc05_send(par, BT_AT_Run(cmd_id));
}

static uint8_t hc05_set_name(HC05_par *par, const char *name) {
	char cmd[32];
	if (BT_AT_FormatName(cmd, sizeof(cmd), name)) {
		return hc05_send(par, cmd);
	}
	return 0;
}

static uint8_t hc05_set_pin(HC05_par *par, uint32_t pin) {
	char cmd[32];
	if (BT_AT_FormatPin(cmd, sizeof(cmd), pin)) {
		return hc05_send(par, cmd);
	}
	return 0;
}

static uint8_t hc05_set_baud(HC05_par *par, uint32_t baud) {
	return hc05_send(par, BT_AT_SetBaud(baud));
}

static uint8_t hc05_set_role(HC05_par *par, uint8_t role) {
	return hc05_send(par, BT_AT_SetRole(role));
}

static const char* hc05_read(void) {
	rx_new_flag = 0;
	return (const char*)HC05_receive;
}

static const char* hc05_last_tx(void) {
	return (const char*)HC05_transmit;
}

static uint8_t hc05_available(void) {
	return rx_new_flag;
}

static uint8_t hc05_is_busy(void) {
	return tx_busy;
}

void hc05_clear_rx_V1(void) {
	HC05_receive[0] = '\0';
	rx_idx          = 0;
	rx_complete     = 1;
	rx_new_flag     = 0;
}

static void hc05_clear_rx(void) {
	memset((void*)HC05_receive, 0, HC05_RX_BUFFER_SIZE);
	rx_idx      = 0;
	rx_complete = 1;
	rx_new_flag = 0;
}


/******************************************************************************/
/********************** Immutable Flash v-table (HC05_run) ********************/
/******************************************************************************/
static const HC05_run hc05_vtable = {
	.send      = hc05_send,
	.send_at   = hc05_send_at,
	.set_name  = hc05_set_name,
	.set_pin   = hc05_set_pin,
	.set_baud  = hc05_set_baud,
	.set_role  = hc05_set_role,
	.read      = hc05_read,
	.last_tx   = hc05_last_tx,
	.available = hc05_available,
	.is_busy   = hc05_is_busy,
	.clear_rx  = hc05_clear_rx
};

/******************************************************************************/
/****************************** Initialization ********************************/
/******************************************************************************/
HC05_Handler HC05_enable(uint32_t baudrate) {
	HC05_Handler instance = {
		.par = {
			.usart_gpio    = dev()->gpio->a,
			.ctrl_gpio     = NULL,
			.usart         = dev()->usart->usart2,
			.irqn          = USART2_IRQn,
			.tx_pin        = HC05_DEFAULT_TX_PIN,
			.rx_pin        = HC05_DEFAULT_RX_PIN,
			.tx_af         = HC05_DEFAULT_TX_AF,
			.rx_af         = HC05_DEFAULT_RX_AF,
			.state_pin     = HC05_DEFAULT_STATE_PIN,
			.en_pin        = HC05_DEFAULT_EN_PIN,
			.baudrate      = (baudrate > 0U) ? baudrate : 9600U,
			.pclk_hz       = dev()->get->pclk1(),
			.nvic_priority = HC05_DEFAULT_IRQ_PRIO
		},
		.run = &hc05_vtable
	};

	/* Reset static RX/TX buffers & state */
	HC05_receive[0]  = '\0';
	HC05_transmit[0] = '\0';
	rx_idx           = 0;
	rx_complete      = 1;
	rx_new_flag      = 0;
	tx_idx           = 0;
	tx_busy          = 0;

	HC05_par *p = &instance.par;

	/* Enable peripheral clocks via dev() */
	dev()->run->enable_peripheral(p->usart_gpio);
	dev()->run->enable_peripheral(p->usart);

	/* Configure PA2 (TX) and PA3 (RX) using gpio() v-table */
	gpio()->moder(p->usart_gpio, 2U, p->tx_pin);   // Alternate Function
	gpio()->ospeed(p->usart_gpio, 3U, p->tx_pin);  // Very High Speed
	gpio()->pupd(p->usart_gpio, 1U, p->tx_pin);    // Pull-up
	gpio()->af(p->usart_gpio, p->tx_af, p->tx_pin);

	gpio()->moder(p->usart_gpio, 2U, p->rx_pin);   // Alternate Function
	gpio()->ospeed(p->usart_gpio, 3U, p->rx_pin);  // Very High Speed
	gpio()->pupd(p->usart_gpio, 1U, p->rx_pin);    // Pull-up
	gpio()->af(p->usart_gpio, p->rx_af, p->rx_pin);

	/* Optional EN / STATE pins */
	if (!exe()->isPtrNull(p->ctrl_gpio)) {
		dev()->run->enable_peripheral(p->ctrl_gpio);
		if (p->en_pin != 0xFF) {
			gpio()->moder(p->ctrl_gpio, 1U, p->en_pin);    // Output
		}
		if (p->state_pin != 0xFF) {
			gpio()->moder(p->ctrl_gpio, 0U, p->state_pin); // Input
		}
	}

	/* Plug ISR handlers into your existing irq()->uart->usart2 dispatcher */
	irq()->uart->usart2->rxne = hc05_usart2_rxne;
	irq()->uart->usart2->idle = hc05_usart2_idle;
	irq()->uart->usart2->txe  = hc05_usart2_txe;
	irq()->uart->usart2->tc   = hc05_usart2_tc;
	/* Configure USART2 registers */
	USART_TypeDef *usart = p->usart;
	CLEAR_REG(usart->CR1);
	CLEAR_REG(usart->CR2);
	CLEAR_REG(usart->CR3);
	WRITE_REG(usart->BRR, (p->pclk_hz + (p->baudrate / 2U)) / p->baudrate);
	//WRITE_REG(usart->CR1, USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE_RXFNEIE | USART_CR1_IDLEIE | USART_CR1_UE);
	WRITE_REG(usart->CR1, USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE_RXFNEIE | USART_CR1_UE);
	/* Configure NVIC via dev() */
	dev()->run->irq_setpriority(p->irqn, p->nvic_priority);
	dev()->run->enable_irq(p->irqn);
	return instance;
}

/*** EOF ***/

