/*************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: STM32G4
Date:     23/01/2026
*************************************************************************/

/*** Library ***/
#include "st7789.h"
#include <stdlib.h>
#include <math.h>

/*** Define & Macros ***/
// Optional X/Y offsets for 240x240 modules
#define ST7789_X_OFFSET 0
#define ST7789_Y_OFFSET 0

#define ST_CMD_DELAY 0x80 // special signifier for command lists

#define ST77XX_NOP 0x00
#define ST77XX_SWRESET 0x01
#define ST77XX_RDDID 0x04
#define ST77XX_RDDST 0x09

#define ST77XX_SLPIN 0x10
#define ST77XX_SLPOUT 0x11
#define ST77XX_PTLON 0x12
#define ST77XX_NORON 0x13

#define ST77XX_INVOFF 0x20
#define ST77XX_INVON 0x21
#define ST77XX_DISPOFF 0x28
#define ST77XX_DISPON 0x29
#define ST77XX_CASET 0x2A
#define ST77XX_RASET 0x2B
#define ST77XX_RAMWR 0x2C
#define ST77XX_RAMRD 0x2E

#define ST77XX_PTLAR 0x30
#define ST77XX_TEOFF 0x34
#define ST77XX_TEON 0x35
#define ST77XX_MADCTL 0x36
#define ST77XX_COLMOD 0x3A

#define ST77XX_MADCTL_MY 0x80
#define ST77XX_MADCTL_MX 0x40
#define ST77XX_MADCTL_MV 0x20
#define ST77XX_MADCTL_ML 0x10
#define ST77XX_MADCTL_RGB 0x00

#define ST77XX_RDID1 0xDA
#define ST77XX_RDID2 0xDB
#define ST77XX_RDID3 0xDC
#define ST77XX_RDID4 0xDD

void st7789_init(ST7789_par* par);

/*** Procedure and Function Definition ***/
static inline void st7789_delay_ms(uint32_t ms)
{
    // bind to your stm32xtool or system delay
    _delay_ms(ms);
}
// Returns the next multiple of 8 >= width
uint16_t _pad_width8(uint16_t width){
	return (width + 7) & ~7;
}

uint16_t _glyph_size_bytes(uint16_t width, uint16_t height){
	return ((width + 7) / 8) * height;
}

static inline void st7789_cs_low(ST7789_par* par) {
	gpio()->clear_pin(par->scl_gpio, par->cs_pin);
}

static inline void st7789_cs_high(ST7789_par* par) {
	gpio()->set_pin(par->scl_gpio, par->cs_pin);
}

static inline void st7789_dc_data(ST7789_par* par) {
	gpio()->set_pin(par->scl_gpio, par->dc_pin);
}

static inline void st7789_dc_cmd(ST7789_par* par) {
	gpio()->clear_pin(par->scl_gpio, par->dc_pin);
}


static inline void st7789_rst_low(ST7789_par* par) {
	gpio()->clear_pin(par->scl_gpio, par->rst_pin);
}

static inline void st7789_rst_high(ST7789_par* par) {
	gpio()->set_pin(par->scl_gpio, par->rst_pin);
}

// Reset the display
static inline void st7789_reset(ST7789_par* par)
{
    st7789_rst_high(par);
    st7789_delay_ms(10);

    st7789_rst_low(par);
    st7789_delay_ms(20);

    st7789_rst_high(par);
    st7789_delay_ms(120);
}

static inline void _spi_wait_txe(SPI_TypeDef *spi, uint32_t timeout)
{
    for( ;!(spi->SR & SPI_SR_TXE) && timeout; timeout--);
}

static inline void _spi_wait_bsy(SPI_TypeDef *spi, uint32_t timeout)
{
    for( ;(spi->SR & SPI_SR_BSY) && timeout ; timeout--);
}

static inline void st7789_spi_tx(ST7789_par* par, uint8_t d)
{
    SPI_TypeDef *spi = par->spi;

    _spi_wait_txe(spi, 1000);
    *(__IO uint8_t*)&spi->DR = d;

    _spi_wait_bsy(spi, 1000);

    // Drain RX to avoid OVR
    (void)spi->DR;
    (void)spi->SR;
}

// Push one byte, non-blocking except TXE
static inline void st7789_spi_tx_fast(ST7789_par* par, uint8_t d)
{
    SPI_TypeDef *spi = par->spi;
    _spi_wait_txe(spi, 1000);
    *(uint8_t*)&spi->DR = d;
}

/**
static inline void st7789_spi_tx(ST7789_par* par, uint8_t d)
{
    SPI_TypeDef *spi = par->spi;

    while(!(spi->SR & SPI_SR_TXE));
    *(__IO uint8_t*)&spi->DR = d;

    while(spi->SR & SPI_SR_BSY);

    (void)spi->DR;
    (void)spi->SR;
}

static inline void st7789_spi_tx_fast(ST7789_par* par, uint8_t d)
{
    SPI_TypeDef *spi = par->spi;
    while(!(spi->SR & SPI_SR_TXE));
    *(__IO uint8_t*)&spi->DR = d;
}
**/

// Flush SPI after a burst
static inline void st7789_spi_flush(ST7789_par* par)
{
    SPI_TypeDef *spi = par->spi;
    _spi_wait_bsy(spi, 1000);
    (void)spi->DR;  // drain RX
    (void)spi->SR;
}

/**
static inline void st7789_spi_flush(ST7789_par* par)
{
    SPI_TypeDef *spi = par->spi;
    while(spi->SR & SPI_SR_BSY);
    (void)spi->DR;
}
**/

// Send a command byte
static inline void st7789_cmd(ST7789_par* par, uint8_t c) {
	st7789_dc_cmd(par);
	st7789_spi_tx_fast(par, c);
}

// Send a data byte
static inline void st7789_data(ST7789_par* par, uint8_t d) {
	st7789_dc_data(par);
	st7789_spi_tx_fast(par, d);
}

static void st7789_set_caset(ST7789_par* par, uint16_t x0, uint16_t x1)
{
	U_dbyte w;
	
	st7789_cmd(par, ST77XX_CASET);
	w.var = (x0 + ST7789_X_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w.var = (x1 + ST7789_X_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	st7789_spi_flush(par);
}

static void st7789_set_raset(ST7789_par* par, uint16_t y0, uint16_t y1)
{
	U_dbyte w;

	st7789_cmd(par, ST77XX_RASET);
	w.var = (y0 + ST7789_Y_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	w.var = (y1 + ST7789_Y_OFFSET); st7789_data(par, w.par.h); st7789_data(par, w.par.l);
	st7789_spi_flush(par);
}

// Initialization sequence
static void st7789_init_seq(ST7789_par* par) {
    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_SWRESET); // SWRESET
    st7789_spi_flush(par);
    st7789_cs_high(par);

    st7789_delay_ms(150);

    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_SLPOUT); // SLPOUT
    st7789_spi_flush(par);
    st7789_cs_high(par);

    st7789_delay_ms(120);

    // --- CHIP SELECT TOGGLE FIX ---
    // Added st7789_cs_low here because it was left floating high from SLPOUT
    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_COLMOD); // COLMOD
    st7789_data(par, 0x55);         // 16-bit color (RGB565)
    st7789_spi_flush(par);
    st7789_cs_high(par);            // Added CS high for protocol safety

    st7789_cs_low(par);
    st7789_cmd(par, 0x36); // MADCTL
    st7789_data(par, 0x00); // 0x00 = Standard Portrait, 240x320, RGB color order
    st7789_spi_flush(par);
    st7789_cs_high(par);

    // --- CASET: COLUMN ADDRESS SET ---
    st7789_cs_low(par);
    if(ST7789_WIDTH == 240){
    	st7789_set_caset(par, 0x0000, 0x00EF);
    }else{
    	st7789_set_caset(par, 0x0000, 0x001EF);
    }
    st7789_cs_high(par);

    // --- RASET: ROW ADDRESS SET (CRITICAL CHANGE) ---
    st7789_cs_low(par);
    if(ST7789_HEIGHT == 240){
    	st7789_set_raset(par, 0x0000, 0x003F);
    }else{
    	st7789_set_raset(par, 0x0000, 0x0013F);
    }
    st7789_cs_high(par);

    // --- COLOR INVERSION ---
    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_INVOFF); // INVON or INVOFF
    st7789_spi_flush(par);
    st7789_cs_high(par);

    st7789_delay_ms(10);

    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_NORON); // NORON
    st7789_spi_flush(par);
    st7789_cs_high(par);

    st7789_delay_ms(10);

    st7789_cs_low(par);
    st7789_cmd(par, ST77XX_DISPON); // DISPON
    st7789_spi_flush(par);

    st7789_delay_ms(20);
    st7789_cs_high(par);
}
/***/

static void st7789_set_window(ST7789_par* par, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	st7789_set_caset(par, x0, x1);

	st7789_set_raset(par, y0, y1);

	st7789_cmd(par, ST77XX_RAMWR);
}

static void st7789_shift_pixel(ST7789_par* par, uint16_t color) {
	U_dbyte data = { .var = color };
	st7789_data(par, data.par.h);
	st7789_data(par, data.par.l);
}

// Draw a single pixel
static void st7789_draw_pixel(ST7789_par* par, uint16_t x, uint16_t y, uint16_t color) {
	
	if(x >= par->width || y >= par->height) return;

	st7789_set_window(par, x, y, x, y);
	st7789_shift_pixel(par, color);
	st7789_spi_flush(par);
}

static void st7789_fill_pixels(ST7789_par* par, uint16_t color) {
	for (uint16_t y = 0; y < par->height; y++) {
		for (uint16_t x = 0; x < par->width; x++) {
			st7789_draw_pixel(par, x, y, color);
		}
	}
}

static void st7789_fill_screen(ST7789_par* par, uint16_t color){
	U_dbyte cor;
	cor.var = color;
	st7789_set_window(par, 0, 0, par->width, par->height);
	for (uint32_t i = 0; i < (uint32_t)(par->width * par->height); i++) {
		st7789_data(par, cor.par.h);
		st7789_data(par, cor.par.l);
	}
	st7789_spi_flush(par);
}

static void st7789_draw_byte_bits(ST7789_par* par, uint8_t byte, uint16_t fg, uint16_t bg){
	U_dbyte FG = { .var = fg };
	U_dbyte BG = { .var = bg };
	U_byte BYTE = { .var = byte };
	if(BYTE.par.bit7){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit6){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit5){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit4){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit3){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit2){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit1){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
	if(BYTE.par.bit0){st7789_data(par, FG.par.h);st7789_data(par, FG.par.l);}else{st7789_data(par, BG.par.h);st7789_data(par, BG.par.l);}
}

void st7789_draw_bits_fast_V1(ST7789_par* par, uint8_t byte, uint8_t n_bits, uint16_t fg, uint16_t bg) {
    U_dbyte FG = { .var = fg };
    U_dbyte BG = { .var = bg };

    for(int i = 0; i < n_bits; i++) {
        uint8_t bit = 7 - i;
        if(byte & (1 << bit)) {
            st7789_data(par, FG.par.h);
            st7789_data(par, FG.par.l);
        } else {
            st7789_data(par, BG.par.h);
            st7789_data(par, BG.par.l);
        }
    }
}

static inline void st7789_draw_bits_fast(ST7789_par* par, uint8_t byte, uint8_t n_bits, uint16_t fg, uint16_t bg) {
	U_dbyte FG = { .var = fg };
	U_dbyte BG = { .var = bg };

	for (uint8_t mask = 0x80; n_bits; n_bits--, mask >>= 1) {
		if (byte & mask) {
			st7789_data(par, FG.par.h);
			st7789_data(par, FG.par.l);
		} else {
			st7789_data(par, BG.par.h);
			st7789_data(par, BG.par.l);
		}
	}
}

static void st7789_drawfont( ST7789_par* par, const sFONT* font, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;

	const uint8_t read_byte = font->Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font->Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	const uint8_t line_byte = tmp;
	//const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font->Height * line_byte;

	uint16_t w = font->Width;
	uint16_t h = font->Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font->table[memory_address]);
			//st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
			st7789_draw_byte_bits(par, data_byte, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font->table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring( ST7789_par* par, const sFONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont(par, font, c, cursorX, y, fg, bg);
		cursorX += font->Width;
		if(cursorX + font->Width > par->width) break;
	}
}

static void st7789_drawstring_size( ST7789_par* par, const sFONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont(par, font, c, cursorX, y, fg, bg);
		cursorX += font->Width;
		if(cursorX + font->Width > par->width) break;
	}
}

static void st7789_drawfont8x12(ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	const uint8_t first  = 32;   // first ASCII in font
	const sFONT font = { font8x12_Table, 8, 12 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	const uint8_t line_byte = tmp;
	//const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring8x12(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	uint16_t cursorX = x;
	uint16_t cursorY = y;

	while (*str) {
		char c = *str++;
		st7789_drawfont8x12(par, c, cursorX, cursorY, fg, bg);
		cursorX += 8;
		if (cursorX + 8 > par->width) break;
	}
}

static void st7789_drawstring8x12_size(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size)
{
	uint16_t cursorX = x; char c;
	while (size) {
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont8x12(par, c, cursorX, y, fg, bg);
		cursorX += 8;
		if (cursorX + 8 > par->width) break;
	}
}

static void st7789_drawfont12x16(ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
    const uint8_t first  = 32;
    const sFONT font = { font16x16_Table, 12, 16 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring12x16(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
	uint16_t cursorX = x;
	while(*str) {
		char c = *str++;
		st7789_drawfont12x16(par, c, cursorX, y, fg, bg);
		cursorX += 12;
		if(cursorX + 12 > par->width) break;
	}
}

static void st7789_drawstring12x16_size(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size)
{
	uint16_t cursorX = x; char c;
	while(size) {
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont12x16(par, c, cursorX, y, fg, bg);
		cursorX += 12;
		if(cursorX + 12 > par->width) break;
	}
}

static void st7789_drawfont16x24( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font24x24_Table, 16, 24 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring16x24( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont16x24(par, c, cursorX, y, fg, bg);
		cursorX += 16;
		if(cursorX + 16 > par->width) break;
	}
}

static void st7789_drawstring16x24_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont16x24(par, c, cursorX, y, fg, bg);
		cursorX += 16;
		if(cursorX + 16 > par->width) break;
	}
}

static void st7789_drawfont32x32( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font32x32_Table, 32, 32 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring32x32( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont32x32(par, c, cursorX, y, fg, bg);
		cursorX += 32;
		if(cursorX + 32 > par->width) break;
	}
}

static void st7789_drawstring32x32_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont32x32(par, c, cursorX, y, fg, bg);
		cursorX += 32;
		if(cursorX + 32 > par->width) break;
	}
}

static void st7789_drawfont18x32( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font32x32_Table, 18, 32 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring18x32( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont18x32(par, c, cursorX, y, fg, bg);
		cursorX += 18;
		if(cursorX + 18 > par->width) break;
	}
}

static void st7789_drawstring18x32_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont18x32(par, c, cursorX, y, fg, bg);
		cursorX += 18;
		if(cursorX + 18 > par->width) break;
	}
}

static void st7789_drawfont48x48( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font48x48_Table, 48, 48 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring48x48( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont48x48(par, c, cursorX, y, fg, bg);
		cursorX += 48;
		if(cursorX + 48 > par->width) break;
	}
}

static void st7789_drawstring48x48_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont48x48(par, c, cursorX, y, fg, bg);
		cursorX += 48;
		if(cursorX + 48 > par->width) break;
	}
}

static void st7789_drawfont24x48( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font48x48_Table, 24, 48 };

	const uint8_t read_byte = font.Width / BYTE_BITS;
	uint8_t tmp = read_byte; (void)tmp;
	const uint8_t line_remainder = font.Width % BYTE_BITS;
	if(line_remainder){ tmp += 1; }
	/*** BYTES PER LINE ***/
	//const uint8_t line_byte = tmp;
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	uint16_t base = (c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	for(uint8_t row = 0; row < h; row++) {
		uint8_t b = 0;
		for( ; b < read_byte; b++) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, BYTE_BITS, fg, bg);
		}
		if(line_remainder > 0) {
			uint32_t memory_address = base + (line_byte * row) + b;
			uint8_t data_byte = pgm_read_byte(&font.table[memory_address]);
			st7789_draw_bits_fast(par, data_byte, line_remainder, fg, bg);
		}
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring24x48( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg )
{
	uint16_t cursorX = x;
	while(*str){
		char c = *str++;
		st7789_drawfont24x48(par, c, cursorX, y, fg, bg);
		cursorX += 24;
		if(cursorX + 24 > par->width) break;
	}
}

static void st7789_drawstring24x48_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont24x48(par, c, cursorX, y, fg, bg);
		cursorX += 24;
		if(cursorX + 24 > par->width) break;
	}
}

/**
static void st7789_drawfont64x64( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg ){
	const uint8_t first = 32;
	const sFONT font = { font64x64_Table, 64, 64 };
	const uint8_t line_byte = font.Height / BYTE_BITS;

	if(c < first || c > 126) return;

	// Change to uint32_t to prevent 16-bit multiplication memory truncation
	uint32_t base = (uint32_t)(c - first) * font.Height * line_byte;

	uint16_t w = font.Width;
	uint16_t h = font.Height;
	if(x + w > par->width)  w = par->width - x;
	if(y + h > par->height) h = par->height - y;

	st7789_set_window(par, x, y, x + w - 1, y + h - 1);

	// Ensure row loop uses proper 32-bit math offsets
	for(uint32_t row = 0; row < h; row++) {
		uint8_t byte0 = pgm_read_byte(&font.table[base + (row * line_byte) + 0]);
		uint8_t byte1 = pgm_read_byte(&font.table[base + (row * line_byte) + 1]);
		uint8_t byte2 = pgm_read_byte(&font.table[base + (row * line_byte) + 2]);
		uint8_t byte3 = pgm_read_byte(&font.table[base + (row * line_byte) + 3]);
		uint8_t byte4 = pgm_read_byte(&font.table[base + (row * line_byte) + 4]);
		uint8_t byte5 = pgm_read_byte(&font.table[base + (row * line_byte) + 5]);
		uint8_t byte6 = pgm_read_byte(&font.table[base + (row * line_byte) + 6]);
		uint8_t byte7 = pgm_read_byte(&font.table[base + (row * line_byte) + 7]);


		st7789_draw_bits_fast( par, byte0, 8, fg, bg );
		st7789_draw_bits_fast( par, byte1, 8, fg, bg );
		st7789_draw_bits_fast( par, byte2, 8, fg, bg );
		st7789_draw_bits_fast( par, byte3, 8, fg, bg );
		st7789_draw_bits_fast( par, byte4, 8, fg, bg );
		st7789_draw_bits_fast( par, byte5, 8, fg, bg );
		st7789_draw_bits_fast( par, byte6, 8, fg, bg );
		st7789_draw_bits_fast( par, byte7, 8, fg, bg );
	}
	st7789_spi_flush(par);
}

static void st7789_drawstring64x64_size( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size )
{
	uint16_t cursorX = x;  char c;
	while(size){
		if(*str){ c = *str++; }else{ c = ' '; } size--;
		st7789_drawfont64x64(par, c, cursorX, y, fg, bg);
		cursorX += 64;
		if(cursorX + 64 > par->width) break;
	}
}
**/

static void st7789_draw_line(ST7789_par* par, int x0, int y0, int x1, int y1, uint16_t color)
{
	int dx = abs(x1 - x0);
	int sx = x0 < x1 ? 1 : -1;
	int dy = -abs(y1 - y0);
	int sy = y0 < y1 ? 1 : -1;
	int err = dx + dy; // error term

	while (1) {
		st7789_draw_pixel(par, x0, y0, color); // draw the pixel
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; } // move in x
		if (e2 <= dx) { err += dx; y0 += sy; } // move in y
	}
}

// Draw line using y = m*x + b
static void st7789_draw_line_eq(ST7789_par* par, float m, float b, int x_start, int x_end, uint16_t color){
	if(x_end < x_start) {
		// swap to ensure x_start <= x_end
		int tmp = x_start; x_start = x_end; x_end = tmp;
	}

	for(int x = x_start; x <= x_end; x++) {
		float y_f = (par->height - 1) - m * x + b;
		
		int y = (int)(y_f + 0.5f); // round to nearest integer

		if(x < 0 || x >= (int)par->width) continue;
		if(y < 0 || y >= (int)par->height) continue;

		st7789_draw_pixel(par, x, y, color);
	}
}

static void st7789_draw_circle( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	if(r <= 0) return;

	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_pixel(par, x0 + x, y0 + y, color);
		st7789_draw_pixel(par, x0 + y, y0 + x, color);
		st7789_draw_pixel(par, x0 - y, y0 + x, color);
		st7789_draw_pixel(par, x0 - x, y0 + y, color);
		st7789_draw_pixel(par, x0 - x, y0 - y, color);
		st7789_draw_pixel(par, x0 - y, y0 - x, color);
		st7789_draw_pixel(par, x0 + y, y0 - x, color);
		st7789_draw_pixel(par, x0 + x, y0 - y, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

// Draw circle in real time using equation y = sqrt(r^2 - x^2)
static void st7789_draw_circle_eq(ST7789_par* par, int cx, int cy, int r, uint16_t color){
	for (int x = 0; x <= r; x++) {
		int y = (int)(sqrt(r*r - x*x) + 0.5f); // round to nearest integer

		// plot all 8 symmetric points
		st7789_draw_pixel(par, cx + x, cy + y, color);
		st7789_draw_pixel(par, cx - x, cy + y, color);
		st7789_draw_pixel(par, cx + x, cy - y, color);
		st7789_draw_pixel(par, cx - x, cy - y, color);

		st7789_draw_pixel(par, cx + y, cy + x, color);
		st7789_draw_pixel(par, cx - y, cy + x, color);
		st7789_draw_pixel(par, cx + y, cy - x, color);
		st7789_draw_pixel(par, cx - y, cy - x, color);
	}
}

static void st7789_fill_circle_v1( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	if(r <= 0) return;

	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_line(par, x0 - x, y0 + y, x0 + x, y0 + y, color);
		st7789_draw_line(par, x0 - y, y0 + x, x0 + y, y0 + x, color);
		st7789_draw_line(par, x0 - x, y0 - y, x0 + x, y0 - y, color);
		st7789_draw_line(par, x0 - y, y0 - x, x0 + y, y0 - x, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

static void st7789_fill_circle_v2( ST7789_par* par, int x0, int y0, int r, uint16_t color ){
	int x = r;
	int y = 0;
	int err = 1 - x;

	while(x >= y) {
		st7789_draw_line(par, x0 + x, y0 - y, x0 + x, y0 + y, color);
		st7789_draw_line(par, x0 - x, y0 - y, x0 - x, y0 + y, color);
		st7789_draw_line(par, x0 + y, y0 - x, x0 + y, y0 + x, color);
		st7789_draw_line(par, x0 - y, y0 - x, x0 - y, y0 + x, color);

		y++;

		if(err < 0) {
			err += 2*y + 1;
			} else {
			x--;
			err += 2*(y - x) + 1;
		}
	}
}

static void draw_random_circles(ST7789_par* par, uint8_t num) {
	for(int i = 0; i < num; i++) {
		// Random position
		int x = rand() % par->width;
		int y = rand() % par->height;

		// Random size 1, 2, or 3 pixels
		int size = 1 + (rand() % 8);

		// Random color based on size
		uint16_t color;
		if(size < 3) color = ST77XX_WHITE;
		else if(size < 6) color = ST77XX_YELLOW;
		else color = ST77XX_ORANGE;

		// Draw the star (use your circle function for size >1, pixel for size==1)
		if(size == 1) st7789_draw_pixel(par, x, y, color);
		else st7789_fill_circle_v1(par, x, y, size, color);
	}
}

static void st7789_draw_star5( ST7789_par* par, int cx, int cy, int r_outer, int r_inner, uint16_t color ){
	int x[10];
	int y[10];

	// Start pointing up
	float angle = -M_PI / 2.0f;
	float step  = M_PI / 5.0f; // 36�

	for(int i = 0; i < 10; i++) {
		int r = (i & 1) ? r_inner : r_outer;
		x[i] = cx + (int)(r * cosf(angle));
		y[i] = cy + (int)(r * sinf(angle));
		angle += step;
	}

	// Connect points
	for(int i = 0; i < 10; i++) {
		int j = (i + 1) % 10;
		st7789_draw_line(par, x[i], y[i], x[j], y[j], color);
	}
}

static void st7789_draw_raw_bitmap_fg(ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint16_t fg_color){
	uint16_t total_pixel = w * h;

	uint16_t current_byte_index = 0xFFFF; // invalid initially
	uint8_t byte = 0;

	for (uint16_t pixel = 0; pixel < total_pixel; pixel++) {
		uint16_t x = pixel % w;
		uint16_t y = pixel / w;

		uint16_t byte_index = pixel >> 3;

		// Only read progmem when entering a new byte
		if (byte_index != current_byte_index) {
			current_byte_index = byte_index;
			byte = pgm_read_byte(bitmap + byte_index);
		}

		uint8_t bit = 7 - (pixel & 7);

		if (byte & (1 << bit)) {
			int16_t sx = x0 + x;
			int16_t sy = y0 + y;

			// ignore out-of-bound
			if ((uint16_t)sx >= par->width || (uint16_t)sy >= par->height) continue;

			st7789_draw_pixel(par, sx, sy, fg_color);
		}
	}
}

static void st7789_draw_adjust_bitmap_fg(ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint16_t fg_color){
	uint16_t width = _pad_width8(w);
	uint16_t total_pixel = width * h;

	uint16_t current_byte_index = 0xFFFF; // invalid initially
	uint8_t byte = 0;

	for (uint16_t pixel = 0; pixel < total_pixel; pixel++) {
		uint16_t x = pixel % width;
		uint16_t y = pixel / width;

		uint16_t byte_index = pixel >> 3;

		// Only read progmem when entering a new byte
		if (byte_index != current_byte_index){ // oneshot
			current_byte_index = byte_index;
			byte = pgm_read_byte(bitmap + byte_index);
		}

		uint8_t bit = 7 - (pixel & 7);

		if (byte & (1 << bit)) {
			int16_t sx = x0 + x;
			int16_t sy = y0 + y;

			// ignore out-of-bound
			if ((uint16_t)sx >= par->width || (uint16_t)sy >= par->height) continue;

			st7789_draw_pixel(par, sx, sy, fg_color);
		}
	}
}

static void st7789_dump_buffer( ST7789_par* par, const uint16_t* buf, uint16_t bw, uint16_t bh, uint16_t x0, uint16_t y0, uint16_t transparent ){
	if(!buf) return;

	for(uint16_t y = 0; y < bh; y++){
		uint16_t sy = y0 + y;
		if(sy >= par->height) continue;

		for(uint16_t x = 0; x < bw; x++){
			uint16_t sx = x0 + x;
			if(sx >= par->width) continue;

			uint16_t color = buf[y * bw + x];

			if(color == transparent) continue;

			st7789_draw_pixel(par, sx, sy, color);
		}
	}
}

static void st7789_dump_image( ST7789_par* par, uint16_t x0, uint16_t y0, const uint16_t *img, uint16_t w, uint16_t h, uint16_t transparent ){
	for (uint16_t y = 0; y < h; y++) {
		for (uint16_t x = 0; x < w; x++) {

			uint16_t color = pgm_read_word(img + (y * w + x));

			if (color == transparent)
			continue;   // ?? leave background untouched

			st7789_draw_pixel(par, x0 + x, y0 + y, color);
		}
	}
}

// Test pin blink for debugging
static void st7789_test_pin(ST7789_par* par, uint8_t pin) {
	if(pin >= 8) return;
	for(uint8_t repeat = 0; repeat < 10; repeat++) {
		gpio()->set_pin(par->scl_gpio, pin);
		_delay_ms(200);
		gpio()->clear_pin(par->scl_gpio, pin);
		_delay_ms(200);
	}
}

/*** GPIO Setup ***/
void st7789_setup_gpio(ST7789_par* par)
{
    // Enable GPIO clocks
    if(par->scl_gpio) dev()->run->enable_peripheral(par->scl_gpio);
    if(par->sda_gpio) dev()->run->enable_peripheral(par->sda_gpio);

    // CS, DC, RST -> Output
    if(par->cmd_gpio) {
    	gpio()->moder(par->cmd_gpio, MODE_OUTPUT, par->cs_pin);
    	gpio()->moder(par->cmd_gpio, MODE_OUTPUT, par->dc_pin);
    	gpio()->moder(par->cmd_gpio, MODE_OUTPUT, par->rst_pin);
        //GPIO_moder(par->scl_gpio, par->miso, MODE_INPUT);

    	gpio()->otype(par->cmd_gpio, OUTPUT_PP, par->cs_pin);
    	gpio()->otype(par->cmd_gpio, OUTPUT_PP, par->dc_pin);
    	gpio()->otype(par->cmd_gpio, OUTPUT_PP, par->rst_pin);
        //GPIO_otype(par->scl_gpio, par->miso, 1);

    	gpio()->pupd(par->cmd_gpio, GPIO_NOPULL, par->cs_pin);
    	gpio()->pupd(par->cmd_gpio, GPIO_NOPULL, par->dc_pin);
    	gpio()->pupd(par->cmd_gpio, GPIO_NOPULL, par->rst_pin);
        //GPIO_pupd(par->scl_gpio, par->miso, 1);
    }

    // SPI pins -> Alternate Function
    if(par->sda_gpio) {
    	gpio()->moder(par->sda_gpio, MODE_AF, par->sda_pin);
    	gpio()->otype(par->sda_gpio, OUTPUT_PP, par->sda_pin);
    	gpio()->ospeed(par->sda_gpio, GPIO_SPEED_FREQ_VERY_HIGH, par->sda_pin);
    	gpio()->pupd(par->sda_gpio, GPIO_NOPULL, par->sda_pin);
    	gpio()->af(par->sda_gpio, par->af, par->sda_pin);
    }

    if(par->scl_gpio) {
    	gpio()->moder(par->scl_gpio, MODE_AF, par->scl_pin);
    	gpio()->otype(par->scl_gpio, OUTPUT_PP, par->scl_pin);
    	gpio()->ospeed(par->scl_gpio, GPIO_SPEED_FREQ_VERY_HIGH, par->scl_pin);
    	gpio()->pupd(par->scl_gpio, GPIO_NOPULL, par->scl_pin);
    	gpio()->af(par->scl_gpio, par->af, par->scl_pin);
    }

    // Initial pin states
    if(par->cmd_gpio) {
        gpio()->set_hpin(par->cmd_gpio, (1 << par->cs_pin) | (1 << par->rst_pin));
        gpio()->clear_hpin(par->cmd_gpio, (1 << par->dc_pin));
    }
}

/*** SPI Setup ***/
void st7789_setup_spi(ST7789_par* par)
{
    if(!par->spi) return;

    SPI_TypeDef* spi = par->spi;

    // STM32F - Enable clock
    //if(spi == SPI1) device->system->rcc->APB2ENR |= RCC_APB2ENR_SPI1EN_Msk;
    //else if(spi == SPI2) device->system->rcc->APB1ENR |= RCC_APB1ENR_SPI2EN_Msk;
    //else if(spi == SPI3) device->system->rcc->APB1ENR |= RCC_APB1ENR_SPI3EN_Msk;

    // STM32G
    if(spi == SPI1)
    	RCC->APB2ENR |= RCC_APB2ENR_SPI1EN_Msk;
    else if(spi == SPI2)
    	RCC->APB1ENR1 |= RCC_APB1ENR1_SPI2EN_Msk;
    else if(spi == SPI3)
    	RCC->APB1ENR1 |= RCC_APB1ENR1_SPI3EN_Msk;

    spi->CR1 &= ~SPI_CR1_SPE_Msk;

    // STM32G - FULL RESET of CR1 (important on G4 to avoid inherited state)
    spi->CR1 = 0;

    spi->CR1 =
        SPI_CR1_MSTR_Msk |   // master
        SPI_CR1_SSM_Msk  |   // software slave
        SPI_CR1_SSI_Msk;     // internal NSS high

    // fastest safe default (adjust later if needed)
    exe()->write_field(&spi->CR1, SPI_CR1_BR_Msk, SPI_CR1_BR_Pos,0); // fastest fPCLK / 2
    //set_reg_field_value(&spi->CR1, SPI_CR1_BR_Msk, SPI_CR1_BR_Pos,7); // slowest

    // STM32F - 8-bit, MSB first, 2-line full duplex
    //spi->CR1 &= ~(SPI_CR1_DFF_Msk | SPI_CR1_LSBFIRST_Msk | SPI_CR1_BIDIMODE_Msk);

    // STM32G
    spi->CR1 &= ~(SPI_CR1_LSBFIRST_Msk | SPI_CR1_BIDIMODE_Msk);
    spi->CR2 &= ~SPI_CR2_DS_Msk;
    spi->CR2 |= (7U << SPI_CR2_DS_Pos);

    // mode 0 (safe default for ST7789)
    spi->CR1 &= ~(SPI_CR1_CPOL_Msk | SPI_CR1_CPHA_Msk);

    spi->CR1 |= SPI_CR1_SPE_Msk;
}

/*** Initial Screen ***/
static void boot_screen(ST7789_par* par){
	st7789_cs_low(par);
	st7789_fill_pixels(par, ST77XX_WHITE);
	st7789_fill_screen(par, ST77XX_BLACK);
	st7789_cs_high(par);
}

void welcome_screen(ST7789_par* par){
    st7789_cs_low(par);
    st7789_drawstring16x24(par,"Welcome",60,90,ST77XX_GOLD,ST77XX_BLACK);
    st7789_cs_high(par);
}

/*** ST7789 V-TABLE ***/
static ST7789_run run_setup = {
	.init                 = st7789_init,
	.reset                = st7789_reset,
	.start                = st7789_cs_low,
	.stop                 = st7789_cs_high,
	.draw_pixel           = st7789_draw_pixel,
	.fill_pixels          = st7789_fill_pixels,
	.fill_screen          = st7789_fill_screen,
	.drawstring           = st7789_drawstring,
	.drawstring_size      = st7789_drawstring_size,
	.drawfont8x12         = st7789_drawfont8x12,
	.drawstring8x12       = st7789_drawstring8x12,
	.drawstring8x12_size  = st7789_drawstring8x12_size,
	.drawfont12x16        = st7789_drawfont12x16,
	.drawstring12x16      = st7789_drawstring12x16,
	.drawstring12x16_size = st7789_drawstring12x16_size,
	.drawfont16x24        = st7789_drawfont16x24,
	.drawstring16x24      = st7789_drawstring16x24,
	.drawstring16x24_size = st7789_drawstring16x24_size,
	.drawfont32x32        = st7789_drawfont32x32,
	.drawstring32x32      = st7789_drawstring32x32,
	.drawstring32x32_size = st7789_drawstring32x32_size,
	.drawfont18x32        = st7789_drawfont18x32,
	.drawstring18x32      = st7789_drawstring18x32,
	.drawstring18x32_size = st7789_drawstring18x32_size,
	.drawfont48x48        = st7789_drawfont48x48,
	.drawstring48x48      = st7789_drawstring48x48,
	.drawstring48x48_size = st7789_drawstring48x48_size,
	.drawfont24x48        = st7789_drawfont24x48,
	.drawstring24x48      = st7789_drawstring24x48,
	.drawstring24x48_size = st7789_drawstring24x48_size,
	//.drawfont64x64        = st7789_drawfont64x64,
	//.drawstring64x64_size = st7789_drawstring64x64_size,
	.drawfont64x64         = NULL,
	.drawstring64x64_size  = NULL,
	.draw_line             = st7789_draw_line,
	.draw_line_eq          = st7789_draw_line_eq,
	.draw_circle           = st7789_draw_circle,
	.draw_circle_eq        = st7789_draw_circle_eq,
	.fill_circle_v1        = st7789_fill_circle_v1,
	.fill_circle_v2        = st7789_fill_circle_v2,
	.draw_random_circles   = draw_random_circles,
	.draw_star5            = st7789_draw_star5,
	.draw_raw_bitmap_fg    = st7789_draw_raw_bitmap_fg,
	.draw_adjust_bitmap_fg = st7789_draw_adjust_bitmap_fg,
	.dump_buffer           = st7789_dump_buffer,
	.dump_image            = st7789_dump_image,
	.test_pin              = st7789_test_pin
};

/*** ST7789 INITIALIZE ***/
ST7789_Handle st7789_enable(SPI_TypeDef* spi, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint16_t *fb) {
	/*** ST7789 HANDLER ***/
	ST7789_Handle st;

    // -------------------------
    // Fill fixed parameters
    // -------------------------
    st.par.spi     = spi;
    st.par.cs_pin  = cs_pin;
    st.par.dc_pin  = dc_pin;
    st.par.rst_pin = rst_pin;
    st.par.width   = ST7789_WIDTH;
    st.par.height  = ST7789_HEIGHT;
    st.par.fb      = fb;

    // -------------------------
    // Auto-detect GPIOs/pins
    // -------------------------
    if (spi == SPI1) { // AF5
		st.par.sda_gpio = GPIOA; // MOSI
		st.par.scl_gpio = GPIOA; // SCK
		st.par.cmd_gpio = GPIOA; // cs,dc,rst
		st.par.sda_pin  = 7;     // PA7 = SPI1_MOSI
		st.par.af       = 5;
		st.par.scl_pin  = 5;     // PA5 = SPI1_SCK
	}
	else if (spi == SPI2) { // AF5
		st.par.sda_gpio = GPIOB; // MOSI
		st.par.scl_gpio = GPIOB; // SCK
		st.par.cmd_gpio = GPIOB; // cs,dc,rst
		st.par.sda_pin  = 15;    // PB15 = SPI2_MOSI
		st.par.af       = 5;
		st.par.scl_pin  = 13;     // PB13 = SPI2_SCK
	}
	else if (spi == SPI3) { // AF6
		st.par.sda_gpio = GPIOC; // MOSI
		st.par.scl_gpio = GPIOC; // SCK
		st.par.cmd_gpio = GPIOC; // cs,dc,rst
		st.par.sda_pin  = 12;    // PC12 = SPI3_MOSI
		st.par.af       = 6;
		st.par.scl_pin  = 10;    // PC10 = SPI3_SCK
	}
	else {
		st.par.sda_gpio = NULL;
		st.par.scl_gpio = NULL;
		st.par.cmd_gpio = NULL;
		st.par.sda_pin  = 0;
		st.par.scl_pin  = 0;
	}
    st.run = &run_setup;

    if (st.run->init)  st.run->init(&st.par);

    return st;
}

/*** INIT ***/
void st7789_init(ST7789_par* par) {
	st7789_setup_gpio(par);
	st7789_setup_spi(par);
	st7789_reset(par);
	st7789_init_seq(par);
	boot_screen(par);
	//welcome_screen(&st.par);
}

/*** EOF ***/

