/**
 * c64kit - Sprite API
 */
#ifndef C64KIT_SPRITE_H
#define C64KIT_SPRITE_H

#include <stdbool.h>
#include <stdint.h>

#include "../hw/colors.h"

#define C64KIT_MAX_HARDWARE_SPRITES 8
#define C64KIT_SPRITE_BYTES 64u
#define C64KIT_SPRITE_ALIGNED __attribute__((aligned(C64KIT_SPRITE_BYTES)))

typedef void (*sprite_collision_fn_t)(uint8_t sprite_mask, uint8_t bg_mask);

typedef struct {
    uint8_t index;
    uint16_t data_address;
    uint16_t screen_address;
    uint16_t x;
    uint8_t y;
    c64_color_t color;
    bool enabled;
    bool multicolor;
    bool expand_x;
    bool expand_y;
    bool behind_background;
} sprite_config_t;

bool sprite_set_data_address(uint8_t index, uint16_t data_address, uint16_t screen_address);
void sprite_enable(uint8_t index, bool enabled);
void sprite_set_position(uint8_t index, uint16_t x, uint8_t y);
void sprite_set_color(uint8_t index, c64_color_t color);
void sprite_set_multicolor(uint8_t index, bool enabled);
void sprite_set_expand_x(uint8_t index, bool enabled);
void sprite_set_expand_y(uint8_t index, bool enabled);
void sprite_set_priority_behind_bg(uint8_t index, bool behind_background);

void sprite_set_multicolor_shared(c64_color_t color0, c64_color_t color1);

uint8_t sprite_get_collision_mask(void);
uint8_t sprite_get_bg_collision_mask(void);
void sprite_set_collision_callback(sprite_collision_fn_t callback);
void sprite_poll_collisions(sprite_collision_fn_t callback);
void sprite_update_collisions(void);

bool sprite_apply_config(const sprite_config_t *config);

#endif /* C64KIT_SPRITE_H */
