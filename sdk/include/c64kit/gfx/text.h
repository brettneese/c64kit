/**
 * c64kit - Text Output API
 *
 * Functions for writing text to the C64 screen.
 * Handles PETSCII conversion, positioning, and color.
 */
#ifndef C64KIT_TEXT_H
#define C64KIT_TEXT_H

#include <c64.h>
#include <stdint.h>
#include "../hw/colors.h"

/** Default screen RAM address */
#define C64KIT_SCREEN_RAM ((volatile uint8_t *)0x0400)

/** Screen dimensions */
#define C64KIT_SCREEN_WIDTH  40
#define C64KIT_SCREEN_HEIGHT 25

/**
 * Convert ASCII character to C64 screen code.
 * Handles uppercase letters (the C64 default charset shows uppercase
 * for screen codes 1-26, corresponding to A-Z).
 */
static inline uint8_t text_ascii_to_screencode(char c) {
    if (c >= 'A' && c <= 'Z') return (uint8_t)(c - 'A' + 1);
    if (c >= 'a' && c <= 'z') return (uint8_t)(c - 'a' + 1);
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0' + 48);
    if (c == ' ') return 32;
    if (c == '!') return 33;
    if (c == '"') return 34;
    if (c == '#') return 35;
    if (c == '$') return 36;
    if (c == '%') return 37;
    if (c == '&') return 38;
    if (c == '\'') return 39;
    if (c == '(') return 40;
    if (c == ')') return 41;
    if (c == '*') return 42;
    if (c == '+') return 43;
    if (c == ',') return 44;
    if (c == '-') return 45;
    if (c == '.') return 46;
    if (c == '/') return 47;
    if (c == ':') return 58;
    if (c == ';') return 59;
    if (c == '<') return 60;
    if (c == '=') return 61;
    if (c == '>') return 62;
    if (c == '?') return 63;
    if (c == '@') return 0;
    return 32; /* Default to space */
}

/** Put a single character at screen position (x, y) with color */
static inline void text_put_char(uint8_t x, uint8_t y, char c, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(c);
    COLOR_RAM[offset] = (uint8_t)color;
}

/** Put a raw screen code at position (x, y) with color */
static inline void text_put_code(uint8_t x, uint8_t y, uint8_t code, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    C64KIT_SCREEN_RAM[offset] = code;
    COLOR_RAM[offset] = (uint8_t)color;
}

/** Write a null-terminated string at position (x, y) with color */
static inline void text_put_string(uint8_t x, uint8_t y, const char *str, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    while (*str) {
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(*str);
        COLOR_RAM[offset] = (uint8_t)color;
        ++str;
        ++offset;
    }
}

/** Clear the entire screen with a fill character and color */
static inline void text_clear_screen(uint8_t fill_code, c64_color_t color) {
    for (uint16_t i = 0; i < C64KIT_SCREEN_WIDTH * C64KIT_SCREEN_HEIGHT; ++i) {
        C64KIT_SCREEN_RAM[i] = fill_code;
        COLOR_RAM[i] = (uint8_t)color;
    }
}

/** Write an 8-bit unsigned number at position (x, y) */
static inline void text_put_uint8(uint8_t x, uint8_t y, uint8_t val, c64_color_t color) {
    char buf[4]; /* max "255\0" */
    uint8_t i = 0;

    if (val == 0) {
        text_put_char(x, y, '0', color);
        return;
    }

    /* Build digits in reverse */
    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }

    /* Write in correct order */
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    while (i > 0) {
        --i;
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(buf[i]);
        COLOR_RAM[offset] = (uint8_t)color;
        ++offset;
    }
}

/** Write a 16-bit unsigned number at position (x, y) */
static inline void text_put_uint16(uint8_t x, uint8_t y, uint16_t val, c64_color_t color) {
    char buf[6]; /* max "65535\0" */
    uint8_t i = 0;

    if (val == 0) {
        text_put_char(x, y, '0', color);
        return;
    }

    while (val > 0) {
        buf[i++] = '0' + (uint8_t)(val % 10);
        val /= 10;
    }

    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    while (i > 0) {
        --i;
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(buf[i]);
        COLOR_RAM[offset] = (uint8_t)color;
        ++offset;
    }
}

#endif /* C64KIT_TEXT_H */
