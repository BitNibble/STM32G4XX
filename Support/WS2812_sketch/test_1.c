#include "stm32g4xx.h"
#include "ws2812_dma.h"

// Optional predefined color constants
static const ws2812_rgb_t COLOR_RED   = {255, 0,   0};
static const ws2812_rgb_t COLOR_GREEN = {0,   255, 0};
static const ws2812_rgb_t COLOR_BLUE  = {0,   0,   255};

int main(void) {
    ws2812_init();

    while (1) {
        // 1. Direct struct field access
        ws2812_leds[0].r = 255;
        ws2812_leds[0].g = 100;
        ws2812_leds[0].b = 0;

        // 2. C99 compound literal assignment
        ws2812_leds[1] = (ws2812_rgb_t){ .r = 0, .g = 255, .b = 128 };

        // 3. Helper functions with struct values
        ws2812_set_pixel(2, COLOR_BLUE);

        // Push ws2812_leds[] to hardware via DMA
        ws2812_show();

        // You can safely edit ws2812_leds[] immediately after ws2812_show() returns!
        // Because ws2812_leds[] was already serialized into pwm_buffer, modifying it
        // now will NOT corrupt the active DMA transfer.
        for (uint16_t i = 0; i < WS2812_NUM_LEDS; i++) {
            ws2812_leds[i].r >>= 1; // Dim red channel by 50% for next frame
        }

        while (ws2812_is_busy()); // Wait only before calling ws2812_show() again
        for (volatile uint32_t d = 0; d < 8000000; d++);
    }
}

