/**
 * c64kit - Text Output API
 */
#ifndef C64KIT_TEXT_H
#define C64KIT_TEXT_H

#include <stdint.h>

#include "../hw/colors.h"

#define C64KIT_SCREEN_RAM ((volatile uint8_t *)0x0400)
#define C64KIT_SCREEN_WIDTH 40
#define C64KIT_SCREEN_HEIGHT 25

uint8_t text_ascii_to_screencode(char c);
void text_put_char(uint8_t x, uint8_t y, char c, c64_color_t color);
void text_put_code(uint8_t x, uint8_t y, uint8_t code, c64_color_t color);
void text_put_string(uint8_t x, uint8_t y, const char *str, c64_color_t color);
void text_clear_screen(uint8_t fill_code, c64_color_t color);
void text_put_uint8(uint8_t x, uint8_t y, uint8_t val, c64_color_t color);
void text_put_uint16(uint8_t x, uint8_t y, uint16_t val, c64_color_t color);

#endif /* C64KIT_TEXT_H */
