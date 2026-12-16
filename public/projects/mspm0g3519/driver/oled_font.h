#ifndef OLED_FONT_H
#define OLED_FONT_H

#include <stdint.h>

#define OLED_FONT_ASCII_COUNT       (95U)
#define OLED_FONT_HANZI16_COUNT     (2U)
#define OLED_FONT_HANZI32_COUNT     (1U)

extern const uint8_t OLED_Font6x8[OLED_FONT_ASCII_COUNT][6];
extern const uint8_t OLED_Font8x16[OLED_FONT_ASCII_COUNT][16];
extern const uint8_t OLED_FontHanzi16[OLED_FONT_HANZI16_COUNT * 2U][16];
extern const uint8_t OLED_FontHanzi32[OLED_FONT_HANZI32_COUNT * 4U][32];

#endif
