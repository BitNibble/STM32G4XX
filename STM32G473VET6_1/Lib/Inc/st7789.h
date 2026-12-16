/************************************************************************
	ST7789
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32G4
Date:     23/01/2026
************************************************************************/
#ifndef _ST7789_H_
	#define _ST7789_H_

/*** Library ***/
#include "stm32g473vet6.h"
#include "arm_systick.h"
#include "st7789_font.h"

#define ST7789_WIDTH  240
#define ST7789_HEIGHT 320 // 240 or 320

/*** Define & Macro ***/
// RGB to RGB656
#define ST7789_RGB565(r,g,b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3))
/*** ST7789 PARAMETER ***/
typedef struct
{
	GPIO_TypeDef*  sda_gpio;
	GPIO_TypeDef*  scl_gpio;
	GPIO_TypeDef*  cmd_gpio;
	SPI_TypeDef* spi;
	uint8_t cs_pin;
	uint8_t dc_pin;
	uint8_t rst_pin;
	uint8_t sda_pin;
	uint8_t af;
	uint8_t scl_pin;
	uint16_t width;
	uint16_t height;
	uint16_t *fb;
}ST7789_par;
/*** ST7789 V-TABLE ***/
typedef const struct
{
	void (*init)( ST7789_par* par);
	void (*reset)( ST7789_par* par);
	void (*start)( ST7789_par* par);
	void (*stop)( ST7789_par* par);
	void (*cmd)( ST7789_par* par, uint8_t c);
	void (*data)( ST7789_par* par, uint8_t d);
	void (*draw_pixel)( ST7789_par* par, uint16_t x, uint16_t y, uint16_t color);
	void (*fill_pixels)(ST7789_par* par, uint16_t color);
	void (*fill_screen)( ST7789_par* par, uint16_t color);
	void (*drawstring)( ST7789_par* par, const sFONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring_size)( ST7789_par* par, const sFONT* font, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size );
	void (*drawfont8x12)( ST7789_par *par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring8x12)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring8x12_size)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont12x16)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring12x16)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring12x16_size)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont16x24)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring16x24)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg);
	void (*drawstring16x24_size)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont32x32)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring32x32)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring32x32_size)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont18x32)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring18x32)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring18x32_size)(ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont48x48)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring48x48)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring48x48_size)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont24x48)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring24x48)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring24x48_size)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*drawfont64x64)( ST7789_par* par, char c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg );
	void (*drawstring64x64_size)( ST7789_par* par, const char* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t size);
	void (*draw_line)( ST7789_par* par, int x0, int y0, int x1, int y1, uint16_t color);
	void (*draw_line_eq)( ST7789_par* par, float m, float b, int x_start, int x_end, uint16_t color);
	void (*draw_circle)( ST7789_par* par, int x0, int y0, int r, uint16_t color);
	void (*draw_circle_eq)( ST7789_par* par, int cx, int cy, int r, uint16_t color);
	void (*fill_circle_v1)( ST7789_par* par, int x0, int y0, int r, uint16_t color);
	void (*fill_circle_v2)( ST7789_par* par, int x0, int y0, int r, uint16_t color);
	void (*draw_random_circles)( ST7789_par* par, uint8_t num);
	void (*draw_star5)( ST7789_par* par, int cx, int cy, int r_outer, int r_inner, uint16_t color );
	void (*draw_raw_bitmap_fg)( ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h,uint16_t fg_color);
	void (*draw_adjust_bitmap_fg)( ST7789_par* par, const uint8_t* bitmap, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h,uint16_t fg_color);
	void (*dump_buffer)( ST7789_par* par, const uint16_t* buf, uint16_t bw, uint16_t bh, uint16_t x0, uint16_t y0, uint16_t transparent);
	void (*dump_image)( ST7789_par* par, uint16_t x0, uint16_t y0, const uint16_t *img, uint16_t w, uint16_t h, uint16_t transparent);
	void (*test_pin)( ST7789_par* par, uint8_t pin);
}ST7789_run;
/*** ST7789 HANDLER ***/
typedef struct
{
	ST7789_par par;
	ST7789_run* run;
}ST7789_Handle;

/*** ST7789 INITIALIZE ***/
ST7789_Handle st7789_enable(SPI_TypeDef* spi, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint16_t *fb);

uint16_t _pad_width8(uint16_t width);
uint16_t _glyph_size_bytes(uint16_t width, uint16_t height);

#endif

/*** EOF ***/

