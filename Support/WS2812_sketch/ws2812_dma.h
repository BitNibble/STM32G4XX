#ifndef WS2812_DMA_H
#define WS2812_DMA_H

#include <stdint.h>
#include <stdbool.h>

#define WS2812_NUM_LEDS  10          // Change to match your strip length
#define WS2812_SYSCLK_HZ 170000000UL // Match your TIM1 clock (170MHz max)

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ws2812_rgb_t;

// Direct-access pixel array (e.g., ws2812_leds[0].r = 255;)
extern ws2812_rgb_t ws2812_leds[WS2812_NUM_LEDS];

void ws2812_init(void);
void ws2812_set_pixel(uint16_t index, ws2812_rgb_t color);
void ws2812_fill(ws2812_rgb_t color);
void ws2812_clear(void);
void ws2812_show(void);
bool ws2812_is_busy(void);

#endif

