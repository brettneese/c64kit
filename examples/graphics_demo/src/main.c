#include <c64kit/c64kit.h>

static uint8_t g_charset_ram[C64KIT_CHARSET_BYTES] __attribute__((aligned(2048)));
static uint8_t g_player_frames[2][64] C64KIT_SPRITE_ALIGNED;
static uint8_t g_star_sprite[64] C64KIT_SPRITE_ALIGNED;
static uint16_t g_player_frame_addrs[2];

static sprite_animation_t g_player_anim;
static uint16_t g_player_x = 120;
static uint8_t g_player_y = 90;
static int8_t g_player_dx = 1;
static int8_t g_player_dy = 1;

static int8_t iabs8(int8_t value) {
    return value < 0 ? (int8_t)-value : value;
}

static void sprite_clear(uint8_t sprite[64]) {
    for (uint8_t i = 0; i < 64; ++i) {
        sprite[i] = 0;
    }
}

static void sprite_plot(uint8_t sprite[64], uint8_t x, uint8_t y) {
    uint16_t offset;

    if (x >= 24 || y >= 21) {
        return;
    }

    offset = (uint16_t)y * 3u + (uint16_t)(x >> 3);
    sprite[offset] |= (uint8_t)(1u << (7u - (x & 7u)));
}

static void build_ball_frame(uint8_t sprite[64], uint8_t radius, bool cross) {
    sprite_clear(sprite);

    for (int8_t y = -10; y <= 10; ++y) {
        for (int8_t x = -10; x <= 10; ++x) {
            int16_t dist = (int16_t)iabs8(x) + (int16_t)iabs8(y);
            if (dist <= radius) {
                sprite_plot(sprite, (uint8_t)(x + 12), (uint8_t)(y + 10));
            }
        }
    }

    if (cross) {
        for (uint8_t i = 0; i < 21; ++i) {
            sprite_plot(sprite, 12, i);
        }
        for (uint8_t i = 2; i < 22; ++i) {
            sprite_plot(sprite, i, 10);
        }
    }
}

static void build_star_sprite(void) {
    sprite_clear(g_star_sprite);

    for (uint8_t i = 6; i < 18; ++i) {
        sprite_plot(g_star_sprite, i, 10);
    }
    for (uint8_t i = 4; i < 17; ++i) {
        sprite_plot(g_star_sprite, 12, i);
    }
}

static void game_init(void) {
    static const uint8_t glyph[8] = {
        0x3C, 0x66, 0xDB, 0xFF, 0xFF, 0xDB, 0x66, 0x3C,
    };

    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_DARK_GRAY);
    text_clear_screen(32, C64_LIGHT_GRAY);

    charset_copy_rom_to_ram((uint16_t)(uintptr_t)g_charset_ram);
    charset_set_char((uint16_t)(uintptr_t)g_charset_ram, 64, glyph);
    charset_activate((uint16_t)(uintptr_t)g_charset_ram, 0x0400, VIC_BANK_0, false);

    text_put_string(2, 1, "PHASE 3 GRAPHICS DEMO", C64_WHITE);
    text_put_string(2, 3, "SPRITES + CHARSET + ANIM", C64_YELLOW);
    text_put_code(0, 0, 64, C64_LIGHT_GREEN);

    build_ball_frame(g_player_frames[0], 10, false);
    build_ball_frame(g_player_frames[1], 9, true);
    build_star_sprite();

    g_player_frame_addrs[0] = (uint16_t)(uintptr_t)&g_player_frames[0][0];
    g_player_frame_addrs[1] = (uint16_t)(uintptr_t)&g_player_frames[1][0];

    sprite_anim_init(&g_player_anim, g_player_frame_addrs, 2, 6, SPRITE_ANIM_PING_PONG);

    sprite_set_multicolor_shared(C64_MEDIUM_GRAY, C64_LIGHT_BLUE);

    {
        sprite_config_t cfg = {
            .index = 0,
            .data_address = g_player_frame_addrs[0],
            .screen_address = 0x0400,
            .x = g_player_x,
            .y = g_player_y,
            .color = C64_WHITE,
            .enabled = true,
            .multicolor = false,
            .expand_x = false,
            .expand_y = false,
            .behind_background = false,
        };
        (void)sprite_apply_config(&cfg);
    }

    {
        multiplexer_config_t mux_cfg = {
            .max_virtual_sprites = 12,
            .first_hardware_sprite = 1,
            .hardware_sprite_count = 7,
            .screen_address = 0x0400,
        };
        multiplexer_init(&mux_cfg);
    }
}

static void game_update(uint16_t frame_counter) {
    int16_t next_x;
    int16_t next_y;

    next_x = (int16_t)g_player_x + g_player_dx;
    next_y = (int16_t)g_player_y + g_player_dy;

    if (next_x < 32) {
        next_x = 32;
        g_player_dx = 1;
    } else if (next_x > 300) {
        next_x = 300;
        g_player_dx = -1;
    }

    if (next_y < 40) {
        next_y = 40;
        g_player_dy = 1;
    } else if (next_y > 220) {
        next_y = 220;
        g_player_dy = -1;
    }

    g_player_x = (uint16_t)next_x;
    g_player_y = (uint8_t)next_y;

    (void)sprite_set_data_address(0, sprite_anim_tick(&g_player_anim), 0x0400);
    sprite_set_position(0, g_player_x, g_player_y);

    multiplexer_clear();
    for (uint8_t i = 0; i < 12; ++i) {
        virtual_sprite_t s = {
            .x = (uint16_t)(20u + ((uint16_t)frame_counter * 2u + (uint16_t)i * 23u) % 300u),
            .y = (uint8_t)(35u + i * 14u),
            .data_address = (uint16_t)(uintptr_t)&g_star_sprite[0],
            .color = (c64_color_t)((i % 14u) + 1u),
            .multicolor = false,
            .expand_x = false,
            .expand_y = false,
            .behind_background = false,
        };
        (void)multiplexer_add(&s);
    }
    multiplexer_begin_frame();

    text_put_string(2, 22, "FRAME:", C64_CYAN);
    text_put_uint16(9, 22, frame_counter, C64_WHITE);

    if (frame_counter == 32) {
        *(volatile uint8_t *)0xC200 = 0x33;
        *(volatile uint8_t *)0xC201 = VIC.spr_ena;
        *(volatile uint8_t *)0xC202 = C64KIT_SCREEN_RAM[0];
        *(volatile uint8_t *)0xC203 = VIC.spr_pos[0].x;
        *(volatile uint8_t *)0xC204 = VIC.spr_pos[0].y;
    }
}

static void game_render(void) {
}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 8,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);

    return 0;
}
