/**
 * c64kit - Game loop implementation
 */
#include <c64kit/game/loop.h>

#include <c64kit/game/input.h>
#include <c64kit/game/raster.h>
#include <c64kit/game/stack_guard.h>
#include <c64kit/hw/vic.h>
#include <c64kit/mem/layout.h>

static game_config_t g_config;

static game_config_t game_default_config(void) {
    game_config_t config;

    config.video_mode = VIDEO_MODE_TEXT;
    config.raster_line = 251;
#ifdef C64KIT_NTSC
    config.frame_rate = FRAME_RATE_NTSC_60HZ;
#else
    config.frame_rate = FRAME_RATE_PAL_50HZ;
#endif
    config.sprite_count = 0;
    config.use_sound = false;
    config.music_tick = 0;

    return config;
}

static void game_apply_video_mode(video_mode_t mode) {
    switch (mode) {
    case VIDEO_MODE_TEXT:
    default:
        vic_set_display_enabled(1);
        vic_set_25_rows(1);
        vic_set_40_columns(1);
        break;
    }
}

void game_run(const game_config_t *config,
              game_init_fn_t init_fn,
              game_update_fn_t update_fn,
              game_render_fn_t render_fn) {
    g_config = game_default_config();

    if (config) {
        g_config = *config;
    }

    game_apply_video_mode(g_config.video_mode);

    mem_bank_out_basic();
    stack_guard_init();
    input_init();

    if (init_fn) {
        init_fn();
    }

    raster_init(g_config.raster_line, 0);

    uint16_t last_frame = raster_get_frame_counter();

    for (;;) {
        uint16_t frame = last_frame;
        while (frame == last_frame) {
            frame = raster_get_frame_counter();
        }
        last_frame = frame;

        input_poll();
        (void)stack_guard_check();

        if (g_config.use_sound && g_config.music_tick) {
            g_config.music_tick();
        }

        if (update_fn) {
            update_fn(frame);
        }

        if (render_fn) {
            render_fn();
        }
    }
}

uint16_t game_get_frame_counter(void) {
    return raster_get_frame_counter();
}
