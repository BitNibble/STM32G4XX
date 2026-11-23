/*************************************************************************
	ST7789_FONTS
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License     
Hardware: ST7789
Date:     23/01/2026
************************************************************************/
#ifndef _ST7789_FONTS_H_
	#define _ST7789_FONTS_H_

/*** Library ***/
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>

#define PROGMEM
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))
#define pgm_read_word(addr) (*(const uint16_t*)(addr))

// Some ready-made 16-bit ('565') color settings:
#define ST77XX_BLACK 0x0000
#define ST77XX_WHITE 0xFFFF
#define ST77XX_RED 0xF800
#define ST77XX_GREEN 0x07E0
#define ST77XX_BLUE 0x001F
#define ST77XX_CYAN 0x07FF
#define ST77XX_MAGENTA 0xF81F
#define ST77XX_YELLOW 0xFFE0
#define ST77XX_ORANGE 0xFC00
#define ST77XX_GOLD 0xFFD0

typedef struct _tFont
{
  const uint8_t *table;
  uint16_t Width;
  uint16_t Height;
} sFONT;

extern const uint8_t font8x12[] PROGMEM;
extern const uint8_t font16x16[] PROGMEM;
extern const uint8_t font24x24[] PROGMEM;
extern const uint8_t font32x32[] PROGMEM;
extern const uint8_t font48x48[] PROGMEM;
//extern const uint8_t font64x64[] PROGMEM;

extern const uint8_t Font8_Table[] PROGMEM;
extern const uint8_t Font12_Table[] PROGMEM;
extern const uint8_t Font16_Table[] PROGMEM;
extern const uint8_t Font20_Table[] PROGMEM;
extern const uint8_t Font24_Table[] PROGMEM;

extern const uint8_t star36x36_outline[180] PROGMEM;
extern const uint8_t star36x36_filled[180] PROGMEM;
extern const uint8_t star42x42_filled[252] PROGMEM;

extern sFONT Font8;
extern sFONT Font12;
extern sFONT Font16;
extern sFONT Font20;
extern sFONT Font24;

#endif

/*** EOF ***/

