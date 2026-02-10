/**
 * c64kit - Charset API
 */
#ifndef C64KIT_CHARSET_H
#define C64KIT_CHARSET_H

#include <stdbool.h>
#include <stdint.h>

#include "../hw/vic.h"

#define C64KIT_CHARSET_BYTES 2048u

bool charset_copy_rom_to_ram(uint16_t destination_address);
void charset_load(const uint8_t *data, uint16_t length, uint16_t destination_address);
void charset_set_char(uint16_t charset_base, uint8_t char_index, const uint8_t glyph[8]);
void charset_activate(uint16_t charset_address, uint16_t screen_address, vic_bank_t bank, bool multicolor_text);

#endif /* C64KIT_CHARSET_H */
