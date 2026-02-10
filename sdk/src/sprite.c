/**
 * c64kit - Sprite API implementation
 */
#include <c64.h>
#include <c64kit/sprites/sprite.h>

#include <c64kit/hw/vic.h>

#define C64KIT_SPRITE_PTR_TABLE_OFFSET 0x03F8u

static sprite_collision_fn_t g_collision_callback = 0;

static bool sprite_index_valid(uint8_t index) {
    return index < C64KIT_MAX_HARDWARE_SPRITES;
}

static uint16_t sprite_vic_bank_base(void) {
    uint8_t vic_bank = (uint8_t)(3u - (CIA2.pra & 0x03u));
    return (uint16_t)vic_bank * 0x4000u;
}

bool sprite_set_data_address(uint8_t index, uint16_t data_address, uint16_t screen_address) {
    volatile uint8_t *sprite_ptr_table;
    uint16_t vic_bank_base;

    if (!sprite_index_valid(index)) {
        return false;
    }

    if ((data_address & 0x003Fu) != 0) {
        return false;
    }

    vic_bank_base = sprite_vic_bank_base();
    if (data_address < vic_bank_base || data_address >= (uint16_t)(vic_bank_base + 0x4000u)) {
        return false;
    }

    if ((screen_address & 0x03FFu) != 0) {
        return false;
    }

    sprite_ptr_table = (volatile uint8_t *)(screen_address + C64KIT_SPRITE_PTR_TABLE_OFFSET);
    sprite_ptr_table[index] = (uint8_t)((data_address - vic_bank_base) >> 6);
    return true;
}

void sprite_enable(uint8_t index, bool enabled) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    bit = (uint8_t)(1u << index);
    if (enabled) {
        VIC.spr_ena |= bit;
    } else {
        VIC.spr_ena &= (uint8_t)~bit;
    }
}

void sprite_set_position(uint8_t index, uint16_t x, uint8_t y) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    VIC.spr_pos[index].x = (uint8_t)(x & 0xFFu);
    VIC.spr_pos[index].y = y;

    bit = (uint8_t)(1u << index);
    if (x > 255u) {
        VIC.spr_hi_x |= bit;
    } else {
        VIC.spr_hi_x &= (uint8_t)~bit;
    }
}

void sprite_set_color(uint8_t index, c64_color_t color) {
    if (!sprite_index_valid(index)) {
        return;
    }
    VIC.spr_color[index] = (uint8_t)color;
}

void sprite_set_multicolor(uint8_t index, bool enabled) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    bit = (uint8_t)(1u << index);
    if (enabled) {
        VIC.spr_mcolor |= bit;
    } else {
        VIC.spr_mcolor &= (uint8_t)~bit;
    }
}

void sprite_set_expand_x(uint8_t index, bool enabled) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    bit = (uint8_t)(1u << index);
    if (enabled) {
        VIC.spr_exp_x |= bit;
    } else {
        VIC.spr_exp_x &= (uint8_t)~bit;
    }
}

void sprite_set_expand_y(uint8_t index, bool enabled) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    bit = (uint8_t)(1u << index);
    if (enabled) {
        VIC.spr_exp_y |= bit;
    } else {
        VIC.spr_exp_y &= (uint8_t)~bit;
    }
}

void sprite_set_priority_behind_bg(uint8_t index, bool behind_background) {
    uint8_t bit;

    if (!sprite_index_valid(index)) {
        return;
    }

    bit = (uint8_t)(1u << index);
    if (behind_background) {
        VIC.spr_bg_prio |= bit;
    } else {
        VIC.spr_bg_prio &= (uint8_t)~bit;
    }
}

void sprite_set_multicolor_shared(c64_color_t color0, c64_color_t color1) {
    VIC.spr_mcolors[0] = (uint8_t)color0;
    VIC.spr_mcolors[1] = (uint8_t)color1;
}

uint8_t sprite_get_collision_mask(void) {
    return VIC.spr_coll;
}

uint8_t sprite_get_bg_collision_mask(void) {
    return VIC.spr_bg_coll;
}

void sprite_set_collision_callback(sprite_collision_fn_t callback) {
    g_collision_callback = callback;
}

void sprite_poll_collisions(sprite_collision_fn_t callback) {
    uint8_t sprite_mask = VIC.spr_coll;
    uint8_t bg_mask = VIC.spr_bg_coll;

    if (callback && (sprite_mask || bg_mask)) {
        callback(sprite_mask, bg_mask);
    }
}

void sprite_update_collisions(void) {
    sprite_poll_collisions(g_collision_callback);
}

bool sprite_apply_config(const sprite_config_t *config) {
    if (!config || !sprite_index_valid(config->index)) {
        return false;
    }

    if (!sprite_set_data_address(config->index, config->data_address, config->screen_address)) {
        return false;
    }

    sprite_set_position(config->index, config->x, config->y);
    sprite_set_color(config->index, config->color);
    sprite_set_multicolor(config->index, config->multicolor);
    sprite_set_expand_x(config->index, config->expand_x);
    sprite_set_expand_y(config->index, config->expand_y);
    sprite_set_priority_behind_bg(config->index, config->behind_background);
    sprite_enable(config->index, config->enabled);

    return true;
}
