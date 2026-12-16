/************************************************************************
    MAIN - STM32G473 + ST7789 + RTC + HC-05
    Based on the user's STM32G473 peripheral framework.

    Buttons (active low, pull-up):
      PD8  MODE   - cycle CLOCK / RTC / BLUETOOTH screens
      PD9  UP     - increment / previous menu item
      PD10 DOWN   - decrement / next menu item
      PD11 NEXT   - next RTC field / edit character
      PD12 BACK   - leave edit / return to CLOCK
      PD13 ENTER  - execute command / confirm Bluetooth edit

    HC-05 connection using USART1 defaults:
      STM32 PA9  USART1_TX  -> HC-05 RXD
      STM32 PA10 USART1_RX  <- HC-05 TXD
      Common GND; use suitable logic-level interfacing for the module.

    IMPORTANT:
      HC-05 full AT mode normally requires KEY/EN high before power-up
      and uses 38400 baud, 8-N-1. The exact KEY/EN wiring is board-specific.
************************************************************************/
#include "stm32gxxx_rcc.h"
#include "arm_systick.h"
#include "st7789.h"
#include "function.h"
#include "stm32gxxx_rtc.h"
#include "stm32gxxx_usart1.h"
#include "stm32gxxx_adc1.h"
#include "explode.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define BG_COLOUR          0x0000
//#define BG_COLOUR          ST77XX_GREEN
#define BTN_ALL_MASK       (0x3FU << 8)
#define BTN_MODE_PIN       (1UL << 8)   /* PD8  */
#define BTN_UP_PIN         (1UL << 9)   /* PD9  */
#define BTN_DOWN_PIN       (1UL << 10)  /* PD10 */
#define BTN_NEXT_PIN       (1UL << 11)  /* PD11 */
#define BTN_BACK_PIN       (1UL << 12)  /* PD12 */
#define BTN_ENTER_PIN      (1UL << 13)  /* PD13 */

#define HC05_AT_BAUD       38400U
#define HC05_NAME_LENGTH   10U
#define HC05_PIN_LENGTH    6U
#define BT_RX_TEXT_LENGTH  64U

typedef enum {
    SCREEN_CLOCK = 0,
    SCREEN_RTC,
    SCREEN_BLUETOOTH,
    SCREEN_COUNT
} screen_t;

typedef enum {
    RTC_FIELD_HOUR = 0,
    RTC_FIELD_MINUTE,
    RTC_FIELD_SECOND,
    RTC_FIELD_DAY,
    RTC_FIELD_MONTH,
    RTC_FIELD_YEAR,
    RTC_FIELD_WEEKDAY,
    RTC_FIELD_COUNT
} rtc_field_t;

typedef enum {
    BT_EDIT_NONE = 0,
    BT_EDIT_NAME,
    BT_EDIT_PIN,
    BT_EDIT_ROLE
} bt_edit_t;

typedef enum {
    BT_CMD_TEST = 0,
    BT_CMD_VERSION,
    BT_CMD_GET_NAME,
    BT_CMD_SET_NAME,
    BT_CMD_GET_PIN,
    BT_CMD_SET_PIN,
    BT_CMD_GET_ROLE,
    BT_CMD_SET_ROLE,
    BT_CMD_GET_UART,
    BT_CMD_RESET,
    BT_CMD_COUNT
} bt_command_t;

static ST7789_Handle lcd;
static EXPLODE_Handle buttons;
static screen_t screen = SCREEN_CLOCK;
static screen_t screen_p = SCREEN_CLOCK;
static rtc_field_t rtc_field = RTC_FIELD_HOUR;
static bt_command_t bt_selection = BT_CMD_TEST;
static bt_edit_t bt_edit = BT_EDIT_NONE;

static char hc05_name[HC05_NAME_LENGTH + 1U] = "G473_CTRL";
static char hc05_pin[HC05_PIN_LENGTH + 1U] = "123456";
static uint8_t hc05_role = 0U; /* 0 = slave, 1 = master */
static uint8_t edit_cursor = 0U;
static char bt_response[BT_RX_TEXT_LENGTH] = "No response yet";
static uint8_t bt_response_len = 0U;
static uint8_t ui_dirty = 1U;
static uint8_t last_clock_second = 0xFFU;

static const char *rtc_field_name[RTC_FIELD_COUNT] = {
    "HOUR", "MINUTE", "SECOND", "DAY", "MONTH", "YEAR", "WEEKDAY"
};

static const char *bt_command_name[BT_CMD_COUNT] = {
    "AT test", "Read version", "Read name", "Set name",
    "Read PIN", "Set PIN", "Read role", "Set role",
    "Read UART", "Reset module"
};

static const char hc05_charset[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";

static uint8_t rtc_days_in_month(uint8_t month, uint8_t year)
{
    static const uint8_t days[12] = {
        31U, 28U, 31U, 30U, 31U, 30U,
        31U, 31U, 30U, 31U, 30U, 31U
    };
    if (month < 1U || month > 12U) return 31U;
    if (month == 2U && ((year % 4U) == 0U)) return 29U;
    return days[month - 1U];
}

static void rtc_adjust_field(int8_t direction)
{
    uint8_t value;
    switch (rtc_field) {
        case RTC_FIELD_HOUR:
            value = rtc()->get->hour();
            rtc()->set->hour((uint8_t)((direction > 0) ? ((value + 1U) % 24U) : ((value == 0U) ? 23U : (value - 1U))));
            break;
        case RTC_FIELD_MINUTE:
            value = rtc()->get->minute();
            rtc()->set->minute((uint8_t)((direction > 0) ? ((value + 1U) % 60U) : ((value == 0U) ? 59U : (value - 1U))));
            break;
        case RTC_FIELD_SECOND:
            value = rtc()->get->second();
            rtc()->set->second((uint8_t)((direction > 0) ? ((value + 1U) % 60U) : ((value == 0U) ? 59U : (value - 1U))));
            break;
        case RTC_FIELD_DAY: {
            uint8_t month = rtc()->get->month();
            uint8_t year = rtc()->get->year();
            uint8_t max_day = rtc_days_in_month(month, year);
            value = rtc()->get->day();
            if (direction > 0) value = (value >= max_day) ? 1U : (uint8_t)(value + 1U);
            else value = (value <= 1U) ? max_day : (uint8_t)(value - 1U);
            rtc()->set->day(value);
            break;
        }
        case RTC_FIELD_MONTH: {
            value = rtc()->get->month();
            value = (direction > 0) ? ((value >= 12U) ? 1U : (uint8_t)(value + 1U))
                                   : ((value <= 1U) ? 12U : (uint8_t)(value - 1U));
            rtc()->set->month(value);
            if (rtc()->get->day() > rtc_days_in_month(value, rtc()->get->year()))
                rtc()->set->day(rtc_days_in_month(value, rtc()->get->year()));
            break;
        }
        case RTC_FIELD_YEAR: {
            value = rtc()->get->year();
            value = (direction > 0) ? (uint8_t)((value + 1U) % 100U)
                                   : (uint8_t)((value == 0U) ? 99U : value - 1U);
            rtc()->set->year(value);
            if (rtc()->get->day() > rtc_days_in_month(rtc()->get->month(), value))
                rtc()->set->day(rtc_days_in_month(rtc()->get->month(), value));
            break;
        }
        case RTC_FIELD_WEEKDAY:
            value = rtc()->get->weekday();
            value = (direction > 0) ? ((value >= 7U) ? 1U : (uint8_t)(value + 1U))
                                   : ((value <= 1U) ? 7U : (uint8_t)(value - 1U));
            rtc()->set->weekday(value);
            break;
        default: break;
    }
    ui_dirty = 1U;
}

static void bt_clear_response(void)
{
    bt_response_len = 0U;
    bt_response[0] = '\0';
}

static void bt_send_command(const char *command)
{
    if (command == NULL) return;
    if (!usart1()->run->tx_ready()) {
        strncpy(bt_response, "TX busy - try again", sizeof(bt_response) - 1U);
        bt_response[sizeof(bt_response) - 1U] = '\0';
        bt_response_len = (uint8_t)strlen(bt_response);
        ui_dirty = 1U;
        return;
    }
    bt_clear_response();
    usart1()->run->send((const uint8_t *)command, (uint16_t)strlen(command));
    ui_dirty = 1U;
}

static void bt_execute_selection(void)
{
    char command[64];
    command[0] = '\0';

    switch (bt_selection) {
        case BT_CMD_TEST:      strcpy(command, "AT\r\n"); break;
        case BT_CMD_VERSION:   strcpy(command, "AT+VERSION?\r\n"); break;
        case BT_CMD_GET_NAME:  strcpy(command, "AT+NAME?\r\n"); break;
        case BT_CMD_GET_PIN:   strcpy(command, "AT+PSWD?\r\n"); break;
        case BT_CMD_GET_ROLE:  strcpy(command, "AT+ROLE?\r\n"); break;
        case BT_CMD_GET_UART:  strcpy(command, "AT+UART?\r\n"); break;
        case BT_CMD_RESET:     strcpy(command, "AT+RESET\r\n"); break;
        case BT_CMD_SET_NAME:
            bt_edit = BT_EDIT_NAME;
            edit_cursor = 0U;
            ui_dirty = 1U;
            return;
        case BT_CMD_SET_PIN:
            bt_edit = BT_EDIT_PIN;
            edit_cursor = 0U;
            ui_dirty = 1U;
            return;
        case BT_CMD_SET_ROLE:
            bt_edit = BT_EDIT_ROLE;
            ui_dirty = 1U;
            return;
        default: return;
    }
    bt_send_command(command);
}

static void bt_commit_edit(void)
{
    char command[64];
    switch (bt_edit) {
        case BT_EDIT_NAME:
            (void)snprintf(command, sizeof(command), "AT+NAME=%s\r\n", hc05_name);
            bt_send_command(command);
            break;
        case BT_EDIT_PIN:
            (void)snprintf(command, sizeof(command), "AT+PSWD=%s\r\n", hc05_pin);
            bt_send_command(command);
            break;
        case BT_EDIT_ROLE:
            (void)snprintf(command, sizeof(command), "AT+ROLE=%u\r\n", (unsigned)hc05_role);
            bt_send_command(command);
            break;
        default: break;
    }
    bt_edit = BT_EDIT_NONE;
    ui_dirty = 1U;
}

static void bt_edit_character(int8_t direction)
{
    if (bt_edit == BT_EDIT_NAME) {
        uint8_t i;
        for (i = 0U; hc05_charset[i] != '\0'; ++i) {
            if (hc05_name[edit_cursor] == hc05_charset[i]) break;
        }
        if (hc05_charset[i] == '\0') i = 0U;
        if (direction > 0) i = (uint8_t)((i + 1U) % (sizeof(hc05_charset) - 1U));
        else i = (i == 0U) ? (uint8_t)(sizeof(hc05_charset) - 2U) : (uint8_t)(i - 1U);
        hc05_name[edit_cursor] = hc05_charset[i];
    } else if (bt_edit == BT_EDIT_PIN) {
        uint8_t digit = (uint8_t)(hc05_pin[edit_cursor] - '0');
        digit = (direction > 0) ? (uint8_t)((digit + 1U) % 10U)
                               : (uint8_t)((digit == 0U) ? 9U : digit - 1U);
        hc05_pin[edit_cursor] = (char)('0' + digit);
    } else if (bt_edit == BT_EDIT_ROLE) {
        hc05_role ^= 1U;
    }
    ui_dirty = 1U;
}

static void bt_process_rx(void)
{
    char ch;
    uint8_t changed = 0U;
    while ((ch = usart1()->run->read_char()) != '\0') {
        if (ch == '\r' || ch == '\n') {
            if (bt_response_len > 0U && bt_response_len < (BT_RX_TEXT_LENGTH - 1U))
                bt_response[bt_response_len++] = ' ';
        } else if ((uint8_t)ch >= 32U && (uint8_t)ch <= 126U) {
            if (bt_response_len >= (BT_RX_TEXT_LENGTH - 1U)) {
                memmove(bt_response, bt_response + 16, BT_RX_TEXT_LENGTH - 17U);
                bt_response_len = BT_RX_TEXT_LENGTH - 17U;
            }
            bt_response[bt_response_len++] = ch;
        }
        bt_response[bt_response_len] = '\0';
        changed = 1U;
    }
    if (changed) ui_dirty = 1U;
}

static void draw_header(const char *title)
{
	//lcd.run->start(&lcd.par);
    //lcd.run->fill_screen(&lcd.par, BG_COLOUR);
    lcd.run->drawstring16x24_size(&lcd.par, (char *)title, 8U, 5U, ST77XX_CYAN, BG_COLOUR, 14U);
    lcd.run->draw_line(&lcd.par, 5, 34, 234, 34, 0x7BEFU);
    //lcd.run->stop(&lcd.par);
}

static void draw_clock_screen(void)
{
    uint8_t date[8] = {0};
    uint8_t time[8] = {0};
    char text[32];

    rtc()->run->dr2vec(date);
    rtc()->run->tr2vec(time);
    draw_header("STM32G473 CLOCK");

    //lcd.run->start(&lcd.par);

    (void)snprintf(text, sizeof(text), "%02u:%02u:%02u",
                   (unsigned)(time[0] * 10U + time[1]),
                   (unsigned)(time[2] * 10U + time[3]),
                   (unsigned)(time[4] * 10U + time[5]));
    lcd.run->drawstring24x48_size(&lcd.par, text, 10U, 57U, ST77XX_WHITE, BG_COLOUR, 8U);

    (void)snprintf(text, sizeof(text), "%02u-%02u-20%02u",
                   (unsigned)(date[5] * 10U + date[6]),
                   (unsigned)(date[3] * 10U + date[4]),
                   (unsigned)(date[0] * 10U + date[1]));
    lcd.run->drawstring16x24_size(&lcd.par, text, 22U, 126U, ST77XX_GREEN, BG_COLOUR, 14U);
    lcd.run->drawstring12x16_size(&lcd.par, (char *)WeekDay_String(date[2]), 22U, 160U, ST77XX_YELLOW, BG_COLOUR, 14U);
    {
        char temperature[20];
        func()->float_to_string(adc1()->run->temp_read_celsius(), temperature, sizeof(temperature));
        strcat(temperature, " C");
        lcd.run->drawstring12x16_size(&lcd.par, temperature, 22U, 184U, ST77XX_ORANGE, BG_COLOUR, 10U);
    }
    lcd.run->drawstring12x16_size(&lcd.par, "MODE: RTC / BLUETOOTH", 8U, 211U, ST77XX_CYAN, BG_COLOUR, 21U);

    //lcd.run->stop(&lcd.par);
}

static void draw_rtc_screen(void)
{
    char text[32];
    draw_header("RTC CONFIGURATION");

    //lcd.run->start(&lcd.par);

    (void)snprintf(text, sizeof(text), "Time  %02u:%02u:%02u",
                   (unsigned)rtc()->get->hour(),
                   (unsigned)rtc()->get->minute(),
                   (unsigned)rtc()->get->second());
    lcd.run->drawstring16x24_size(&lcd.par, text, 8U, 48U, ST77XX_WHITE, BG_COLOUR, 18U);

    (void)snprintf(text, sizeof(text), "Date  %02u/%02u/20%02u",
                   (unsigned)rtc()->get->day(),
                   (unsigned)rtc()->get->month(),
                   (unsigned)rtc()->get->year());
    lcd.run->drawstring16x24_size(&lcd.par, text, 8U, 82U, ST77XX_GREEN, BG_COLOUR, 18U);
    lcd.run->drawstring12x16_size(&lcd.par, (char *)WeekDay_String(rtc()->get->weekday()), 8U, 116U, ST77XX_YELLOW, BG_COLOUR, 18U);

    lcd.run->drawstring16x24_size(&lcd.par, "EDIT FIELD:", 8U, 153U, ST77XX_WHITE, BG_COLOUR, 12U);
    lcd.run->drawstring16x24_size(&lcd.par, (char *)rtc_field_name[rtc_field], 8U, 178U, ST77XX_ORANGE, BG_COLOUR, 12U);
    lcd.run->drawstring12x16_size(&lcd.par, "UP/DOWN adjust  NEXT field", 8U, 211U, ST77XX_CYAN, BG_COLOUR, 24U);

    //lcd.run->stop(&lcd.par);
}

static void draw_bluetooth_screen(void)
{
    char text[BT_RX_TEXT_LENGTH];
    draw_header("HC-05 CONTROL");

    //lcd.run->start(&lcd.par);

    lcd.run->drawstring12x16_size(&lcd.par, (char *)bt_command_name[bt_selection],
                                  8U, 43U, ST77XX_YELLOW, BG_COLOUR, 25U);

    if (bt_edit == BT_EDIT_NAME) {
        (void)snprintf(text, sizeof(text), "NAME: %s", hc05_name);
        lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 75U, ST77XX_WHITE, BG_COLOUR, 25U);
        (void)snprintf(text, sizeof(text), "Cursor: %u/%u", (unsigned)(edit_cursor + 1U), HC05_NAME_LENGTH);
        lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 100U, ST77XX_ORANGE, BG_COLOUR, 25U);
    } else if (bt_edit == BT_EDIT_PIN) {
        (void)snprintf(text, sizeof(text), "PIN: %s", hc05_pin);
        lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 75U, ST77XX_WHITE, BG_COLOUR, 25U);
        (void)snprintf(text, sizeof(text), "Cursor: %u/%u", (unsigned)(edit_cursor + 1U), HC05_PIN_LENGTH);
        lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 100U, ST77XX_ORANGE, BG_COLOUR, 25U);
    } else if (bt_edit == BT_EDIT_ROLE) {
        (void)snprintf(text, sizeof(text), "ROLE: %s", hc05_role ? "MASTER" : "SLAVE");
        lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 75U, ST77XX_WHITE, BG_COLOUR, 25U);
    } else {
        lcd.run->drawstring12x16_size(&lcd.par, "UP/DOWN: command", 8U, 75U, ST77XX_WHITE, BG_COLOUR, 25U);
        lcd.run->drawstring12x16_size(&lcd.par, "ENTER: execute/edit", 8U, 100U, ST77XX_WHITE, BG_COLOUR, 25U);
    }

    lcd.run->drawstring12x16_size(&lcd.par, "RESPONSE:", 8U, 139U, ST77XX_CYAN, BG_COLOUR, 12U);
    (void)snprintf(text, sizeof(text), "%s", bt_response);
    lcd.run->drawstring12x16_size(&lcd.par, text, 8U, 161U, ST77XX_GREEN, BG_COLOUR, 28U);
    lcd.run->drawstring12x16_size(&lcd.par, "MODE screen  BACK menu", 8U, 211U, ST77XX_CYAN, BG_COLOUR, 24U);

    //lcd.run->stop(&lcd.par);
}

static void render_screen(void)
{
	lcd.run->start(&lcd.par);
	if(screen != screen_p){
	    	lcd.run->start(&lcd.par);
	    	lcd.run->fill_screen(&lcd.par, BG_COLOUR);
	    	lcd.run->start(&lcd.par);
	    	screen_p = screen;
	}

    switch (screen) {
        case SCREEN_CLOCK:     draw_clock_screen(); break;
        case SCREEN_RTC:       draw_rtc_screen(); break;
        case SCREEN_BLUETOOTH: draw_bluetooth_screen(); break;
        default:               draw_clock_screen(); break;
    }
    lcd.run->stop(&lcd.par);
    ui_dirty = 0U;
}

static void process_buttons(void)
{
    uint32_t pressed = buttons.par.HL;

    if (pressed & BTN_MODE_PIN) {
        screen = (screen_t)((screen + 1U) % SCREEN_COUNT);
        bt_edit = BT_EDIT_NONE;
        ui_dirty = 1U;
        return;
    }

    if (pressed & BTN_BACK_PIN) {
        if (screen == SCREEN_BLUETOOTH && bt_edit != BT_EDIT_NONE) {
            bt_edit = BT_EDIT_NONE;
        } else {
            screen = SCREEN_CLOCK;
        }
        ui_dirty = 1U;
        return;
    }

    if (screen == SCREEN_RTC) {
        if (pressed & BTN_NEXT_PIN) {
            rtc_field = (rtc_field_t)((rtc_field + 1U) % RTC_FIELD_COUNT);
            ui_dirty = 1U;
        } else if (pressed & BTN_UP_PIN) {
            rtc_adjust_field(1);
        } else if (pressed & BTN_DOWN_PIN) {
            rtc_adjust_field(-1);
        }
    } else if (screen == SCREEN_BLUETOOTH) {
        if (bt_edit != BT_EDIT_NONE) {
            if (pressed & BTN_UP_PIN) bt_edit_character(1);
            else if (pressed & BTN_DOWN_PIN) bt_edit_character(-1);
            else if (pressed & BTN_NEXT_PIN) {
                if (bt_edit == BT_EDIT_NAME) edit_cursor = (uint8_t)((edit_cursor + 1U) % HC05_NAME_LENGTH);
                else if (bt_edit == BT_EDIT_PIN) edit_cursor = (uint8_t)((edit_cursor + 1U) % HC05_PIN_LENGTH);
                ui_dirty = 1U;
            } else if (pressed & BTN_ENTER_PIN) {
                bt_commit_edit();
            }
        } else {
            if (pressed & BTN_UP_PIN) {
                bt_selection = (bt_command_t)((bt_selection == 0U) ? (BT_CMD_COUNT - 1U) : (bt_selection - 1U));
                ui_dirty = 1U;
            } else if (pressed & BTN_DOWN_PIN) {
                bt_selection = (bt_command_t)((bt_selection + 1U) % BT_CMD_COUNT);
                ui_dirty = 1U;
            } else if (pressed & BTN_ENTER_PIN) {
                bt_execute_selection();
            }
        }
    }
}

int main(void)
{
    rcc()->run->init();
    dev()->run->enable_fpu();
    dev()->run->enable_battery_charging();

    /* RTC: retain the existing framework's backup-domain initialization. */
    rtc()->run->init();

    /* Six external active-low buttons on PD8..PD13. */
    dev()->run->enable_peripheral(GPIOD);
    gpio()->hmoder(GPIOD, MODE_INPUT, BTN_ALL_MASK);
    gpio()->hpupd(GPIOD, GPIO_PULLUP, BTN_ALL_MASK);
    buttons = EXPLODE_enable();

    /* LCD uses the same SPI3 and control-pin mapping as the supplied main.c. */
    lcd = st7789_enable(SPI3, 7U, 8U, 9U, NULL);

    /* USART1 defaults in your driver: PA9/PA10 AF7, DMA RX/TX, 38400 baud. */
    usart1()->par->baudrate = HC05_AT_BAUD;
    usart1()->run->init(usart1()->par);
    usart1()->run->start_rx();

    /* Optional existing ADC temperature sensor initialization. */
    adc1()->run->temp_init();

    lcd.run->start(&lcd.par);
    lcd.run->fill_screen(&lcd.par, BG_COLOUR);
    lcd.run->stop(&lcd.par);
    ui_dirty = 1U;

    while (1) {
        if (buttons.run->update(&buttons.par, GPIOD->IDR & BTN_ALL_MASK)) {
            process_buttons();
        }

        if (screen == SCREEN_BLUETOOTH) {
            bt_process_rx();
        }

        if (screen == SCREEN_CLOCK && rtc()->get->second() != last_clock_second) {
            last_clock_second = rtc()->get->second();
            ui_dirty = 1U;
        }

        if (ui_dirty) render_screen();

    }
}

/*** EOF ***/
