/**
 * c64kit - Charset API implementation
 */
#include <c64.h>
#include <6502.h>
#include <c64kit/gfx/charset.h>

#include <c64kit/mem/layout.h>

bool charset_copy_rom_to_ram(uint16_t destination_address) {
    uint8_t old_port;
    const volatile uint8_t *char_rom = (const volatile uint8_t *)0xD000;
    volatile uint8_t *dest = (volatile uint8_t *)destination_address;

    old_port = *(volatile uint8_t *)C64_PROCESSOR_PORT;

    SEI();
    /* Map character ROM at $D000 by hiding I/O while keeping ROMs visible. */
    *(volatile uint8_t *)C64_PROCESSOR_PORT = (uint8_t)((old_port & 0xF8u) | 0x03u);

    for (uint16_t i = 0; i < C64KIT_CHARSET_BYTES; ++i) {
        dest[i] = char_rom[i];
    }

    *(volatile uint8_t *)C64_PROCESSOR_PORT = old_port;
    CLI();

    return true;
}

void charset_load(const uint8_t *data, uint16_t length, uint16_t destination_address) {
    volatile uint8_t *dest = (volatile uint8_t *)destination_address;

    if (!data) {
        return;
    }

    for (uint16_t i = 0; i < length; ++i) {
        dest[i] = data[i];
    }
}

void charset_set_char(uint16_t charset_base, uint8_t char_index, const uint8_t glyph[8]) {
    volatile uint8_t *dest;

    if (!glyph) {
        return;
    }

    dest = (volatile uint8_t *)(charset_base + ((uint16_t)char_index * 8u));
    for (uint8_t i = 0; i < 8u; ++i) {
        dest[i] = glyph[i];
    }
}

void charset_activate(uint16_t charset_address, uint16_t screen_address, vic_bank_t bank, bool multicolor_text) {
    vic_config_t config;

    config.screen_address = screen_address;
    config.charset_address = charset_address;
    config.bank = bank;
    config.mode = multicolor_text ? VIC_MODE_MULTICOLOR_TEXT : VIC_MODE_TEXT;

    vic_configure(&config);
}
