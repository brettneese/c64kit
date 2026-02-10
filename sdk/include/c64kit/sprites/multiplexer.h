/**
 * c64kit - Software Sprite Multiplexer
 */
#ifndef C64KIT_MULTIPLEXER_H
#define C64KIT_MULTIPLEXER_H

#include <stdbool.h>
#include <stdint.h>

#include "sprite.h"

#define C64KIT_MULTIPLEXER_MAX_VIRTUAL 24

typedef struct {
    uint8_t max_virtual_sprites;
    uint8_t first_hardware_sprite;
    uint8_t hardware_sprite_count;
    uint16_t screen_address;
} multiplexer_config_t;

typedef struct {
    uint16_t x;
    uint8_t y;
    uint16_t data_address;
    c64_color_t color;
    bool multicolor;
    bool expand_x;
    bool expand_y;
    bool behind_background;
} virtual_sprite_t;

void multiplexer_init(const multiplexer_config_t *config);
void multiplexer_clear(void);
bool multiplexer_add(const virtual_sprite_t *sprite);
void multiplexer_sort_by_y(void);
void multiplexer_begin_frame(void);
void multiplexer_apply(void);
uint8_t multiplexer_count(void);

#endif /* C64KIT_MULTIPLEXER_H */
