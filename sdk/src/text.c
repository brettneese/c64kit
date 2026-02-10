/**
 * c64kit - Text Output API implementation
 */
#include <c64.h>
#include <c64kit/gfx/text.h>

uint8_t text_ascii_to_screencode(char c) {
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
    return 32;
}

void text_put_char(uint8_t x, uint8_t y, char c, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(c);
    COLOR_RAM[offset] = (uint8_t)color;
}

void text_put_code(uint8_t x, uint8_t y, uint8_t code, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    C64KIT_SCREEN_RAM[offset] = code;
    COLOR_RAM[offset] = (uint8_t)color;
}

void text_put_string(uint8_t x, uint8_t y, const char *str, c64_color_t color) {
    uint16_t offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;

    if (!str) {
        return;
    }

    while (*str) {
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(*str);
        COLOR_RAM[offset] = (uint8_t)color;
        ++str;
        ++offset;
    }
}

void text_clear_screen(uint8_t fill_code, c64_color_t color) {
    for (uint16_t i = 0; i < C64KIT_SCREEN_WIDTH * C64KIT_SCREEN_HEIGHT; ++i) {
        C64KIT_SCREEN_RAM[i] = fill_code;
        COLOR_RAM[i] = (uint8_t)color;
    }
}

void text_put_uint8(uint8_t x, uint8_t y, uint8_t val, c64_color_t color) {
    char buf[4];
    uint8_t i = 0;
    uint16_t offset;

    if (val == 0) {
        text_put_char(x, y, '0', color);
        return;
    }

    while (val > 0) {
        buf[i++] = (char)('0' + (val % 10));
        val /= 10;
    }

    offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    while (i > 0) {
        --i;
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(buf[i]);
        COLOR_RAM[offset] = (uint8_t)color;
        ++offset;
    }
}

void text_put_uint16(uint8_t x, uint8_t y, uint16_t val, c64_color_t color) {
    char buf[6];
    uint8_t i = 0;
    uint16_t offset;

    if (val == 0) {
        text_put_char(x, y, '0', color);
        return;
    }

    while (val > 0) {
        buf[i++] = (char)('0' + (uint8_t)(val % 10));
        val /= 10;
    }

    offset = (uint16_t)y * C64KIT_SCREEN_WIDTH + x;
    while (i > 0) {
        --i;
        C64KIT_SCREEN_RAM[offset] = text_ascii_to_screencode(buf[i]);
        COLOR_RAM[offset] = (uint8_t)color;
        ++offset;
    }
}
