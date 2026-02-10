#include <c64kit/c64kit.h>

#define MAP_W 64
#define MAP_H 32

static uint8_t g_tiles[MAP_W * MAP_H];
static uint8_t g_colors[MAP_W * MAP_H];
static uint8_t g_collision[MAP_W * MAP_H];

static tilemap_t g_map;
static uint16_t g_camera_column = 0;
static uint8_t g_reu_present = 0;
static uint8_t g_scroll_tick = 0;

static void map_build(void) {
    for (uint16_t y = 0; y < MAP_H; ++y) {
        for (uint16_t x = 0; x < MAP_W; ++x) {
            uint16_t idx = y * MAP_W + x;
            uint8_t wave = (uint8_t)((x + y) & 0x0Fu);

            g_tiles[idx] = (uint8_t)(32 + wave);
            g_colors[idx] = (uint8_t)((x + y) % 15u + 1u);
            g_collision[idx] = (uint8_t)((y > 24 && ((x + y) & 3u) == 0u) ? 1u : 0u);
        }
    }
}

static void game_init(void) {
    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_DARK_GRAY);

    text_clear_screen(32, C64_LIGHT_GRAY);
    text_put_string(2, 1, "PHASE 8 ADVANCED DEMO", C64_WHITE);
    text_put_string(2, 3, "SCROLL + TILEMAP + REU", C64_YELLOW);

    map_build();
    tilemap_init(&g_map, MAP_W, MAP_H, g_tiles, g_colors, g_collision);

    scroll_region_t region = {
        .x = 0,
        .y = 0,
        .width = 40,
        .height = 25,
    };
    scroll_set_region(&region);
    scroll_set_position(0, 0);
    scroll_apply();

    banking_set_cartridge_mode(BANKING_CART_8K);
    banking_set_cartridge_bank(0);

    reu_init();
    g_reu_present = reu_detect() ? 1 : 0;
}

static void game_update(uint16_t frame_counter) {
    if (++g_scroll_tick >= 3u) {
        g_scroll_tick = 0;
        g_camera_column = (uint16_t)((g_camera_column + 1u) % MAP_W);

        tilemap_render(
            &g_map,
            g_camera_column,
            0,
            0,
            0,
            40,
            24,
            C64KIT_SCREEN_RAM,
            COLOR_RAM
        );
    }

    text_put_string(1, 24, "X:", C64_CYAN);
    text_put_uint16(3, 24, g_camera_column, C64_WHITE);
    text_put_string(10, 24, "REU:", C64_CYAN);
    text_put_uint8(14, 24, g_reu_present, C64_WHITE);

    if ((frame_counter & 63u) == 0) {
        banking_set_cartridge_bank((uint8_t)((frame_counter >> 6) & 0x0Fu));
    }

    if (frame_counter == 24) {
        *(volatile uint8_t *)0xC401 = C64KIT_SCREEN_RAM[0];
        *(volatile uint8_t *)0xC402 = (uint8_t)(g_camera_column & 0xFFu);
        *(volatile uint8_t *)0xC403 = g_reu_present;
        *(volatile uint8_t *)0xC404 = banking_get_cartridge_bank();
        *(volatile uint8_t *)0xC400 = 0x88;
    }
}

static void game_render(void) {
}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
