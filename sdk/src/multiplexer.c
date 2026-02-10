/**
 * c64kit - Software sprite multiplexer implementation
 */
#include <c64kit/sprites/multiplexer.h>
#include <c64kit/game/raster.h>

static multiplexer_config_t g_mux_cfg = {
    .max_virtual_sprites = C64KIT_MULTIPLEXER_MAX_VIRTUAL,
    .first_hardware_sprite = 0,
    .hardware_sprite_count = C64KIT_MAX_HARDWARE_SPRITES,
    .screen_address = 0x0400,
};
static virtual_sprite_t g_virtual_sprites[C64KIT_MULTIPLEXER_MAX_VIRTUAL];
static uint8_t g_virtual_count = 0;
static uint8_t g_pass_count = 0;
static uint8_t g_next_pass = 0;
static uint16_t g_pass_start_line[C64KIT_MULTIPLEXER_MAX_VIRTUAL];

static void multiplexer_apply_pass(uint8_t pass_index) {
    uint8_t hw_count = g_mux_cfg.hardware_sprite_count;
    uint8_t start = (uint8_t)(pass_index * hw_count);
    uint8_t mapped = g_virtual_count > start ? (uint8_t)(g_virtual_count - start) : 0;

    if (mapped > hw_count) {
        mapped = hw_count;
    }

    /* Debug: write to memory at $C000 */
    *(volatile uint8_t *)0xC000 = pass_index;
    *(volatile uint8_t *)0xC001 = mapped;
    *(volatile uint8_t *)0xC002 = hw_count;

    for (uint8_t i = 0; i < mapped; ++i) {
        uint8_t hw = (uint8_t)(g_mux_cfg.first_hardware_sprite + i);
        const virtual_sprite_t *vs = &g_virtual_sprites[(uint8_t)(start + i)];

        /* Debug: save first sprite's Y for debugging */
        if (i == 0) {
            *(volatile uint8_t *)0xC010 = vs->y;
        }

        if (hw >= C64KIT_MAX_HARDWARE_SPRITES) {
            break;
        }

        (void)sprite_set_data_address(hw, vs->data_address, g_mux_cfg.screen_address);
        sprite_set_position(hw, vs->x, vs->y);
        sprite_set_color(hw, vs->color);
        sprite_set_multicolor(hw, vs->multicolor);
        sprite_set_expand_x(hw, vs->expand_x);
        sprite_set_expand_y(hw, vs->expand_y);
        sprite_set_priority_behind_bg(hw, vs->behind_background);
        sprite_enable(hw, true);
    }

    for (uint8_t i = mapped; i < hw_count; ++i) {
        uint8_t hw = (uint8_t)(g_mux_cfg.first_hardware_sprite + i);
        if (hw >= C64KIT_MAX_HARDWARE_SPRITES) {
            break;
        }
        sprite_enable(hw, false);
    }
}

static void multiplexer_line_tick(uint16_t line) {
    if (g_next_pass >= g_pass_count) {
        return;
    }

    if (line >= g_pass_start_line[g_next_pass]) {
        multiplexer_apply_pass(g_next_pass);
        ++g_next_pass;
    }
}

void multiplexer_init(const multiplexer_config_t *config) {
    if (config) {
        g_mux_cfg = *config;
    }

    if (g_mux_cfg.max_virtual_sprites == 0 || g_mux_cfg.max_virtual_sprites > C64KIT_MULTIPLEXER_MAX_VIRTUAL) {
        g_mux_cfg.max_virtual_sprites = C64KIT_MULTIPLEXER_MAX_VIRTUAL;
    }

    if (g_mux_cfg.hardware_sprite_count == 0 || g_mux_cfg.hardware_sprite_count > C64KIT_MAX_HARDWARE_SPRITES) {
        g_mux_cfg.hardware_sprite_count = C64KIT_MAX_HARDWARE_SPRITES;
    }

    if (g_mux_cfg.first_hardware_sprite >= C64KIT_MAX_HARDWARE_SPRITES) {
        g_mux_cfg.first_hardware_sprite = 0;
    }

    g_virtual_count = 0;
    g_pass_count = 0;
    g_next_pass = 0;
    raster_set_line_callback(multiplexer_line_tick);
}

void multiplexer_clear(void) {
    g_virtual_count = 0;
    g_pass_count = 0;
    g_next_pass = 0;
}

bool multiplexer_add(const virtual_sprite_t *sprite) {
    if (!sprite || g_virtual_count >= g_mux_cfg.max_virtual_sprites) {
        return false;
    }

    g_virtual_sprites[g_virtual_count++] = *sprite;
    return true;
}

void multiplexer_sort_by_y(void) {
    for (uint8_t i = 0; i < g_virtual_count; ++i) {
        for (uint8_t j = (uint8_t)(i + 1u); j < g_virtual_count; ++j) {
            if (g_virtual_sprites[j].y < g_virtual_sprites[i].y) {
                virtual_sprite_t temp = g_virtual_sprites[i];
                g_virtual_sprites[i] = g_virtual_sprites[j];
                g_virtual_sprites[j] = temp;
            }
        }
    }
}

void multiplexer_begin_frame(void) {
    uint8_t hw_count = g_mux_cfg.hardware_sprite_count;
    uint8_t pass_count = 0;

    if (hw_count == 0) {
        g_pass_count = 0;
        g_next_pass = 0;
        return;
    }

    multiplexer_sort_by_y();

    if (g_virtual_count == 0) {
        multiplexer_apply_pass(0);
        g_pass_count = 0;
        g_next_pass = 0;
        return;
    }

    pass_count = (uint8_t)((g_virtual_count + hw_count - 1u) / hw_count);
    if (pass_count > C64KIT_MULTIPLEXER_MAX_VIRTUAL) {
        pass_count = C64KIT_MULTIPLEXER_MAX_VIRTUAL;
    }
    g_pass_count = pass_count;
    g_next_pass = 1;  /* Start at pass 1, pass 0 applied immediately */

    /* Set up start lines for passes 1+ (pass 0 is applied immediately) */
    for (uint8_t pass = 1; pass < g_pass_count; ++pass) {
        /* Wait until previous pass's last sprite is done */
        uint8_t prev_last_index = (uint8_t)(pass * hw_count - 1u);
        if (prev_last_index < g_virtual_count) {
            uint8_t prev_last_y = g_virtual_sprites[prev_last_index].y;
            /* Sprite is 21 pixels tall, add margin for safety */
            g_pass_start_line[pass] = (uint16_t)(prev_last_y + 21u + 3u);
        } else {
            g_pass_start_line[pass] = 0;
        }
    }

    /* Apply pass 0 immediately to avoid race condition */
    multiplexer_apply_pass(0);
}

void multiplexer_apply(void) {
    multiplexer_begin_frame();
}

uint8_t multiplexer_count(void) {
    return g_virtual_count;
}
