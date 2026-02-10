/**
 * c64kit - Game Loop API
 *
 * Stable frame loop with raster IRQ timing and callback-based game structure.
 */
#ifndef C64KIT_GAME_LOOP_H
#define C64KIT_GAME_LOOP_H

#include <stdbool.h>
#include <stdint.h>

/* ── Video mode selection ───────────────────────────────────── */

typedef enum {
    VIDEO_MODE_TEXT = 0,
} video_mode_t;

/* ── Frame timing selection ─────────────────────────────────── */

typedef enum {
    FRAME_RATE_PAL_50HZ = 50,
    FRAME_RATE_NTSC_60HZ = 60,
} frame_rate_t;

/* ── Callback function types ────────────────────────────────── */

typedef void (*game_init_fn_t)(void);
typedef void (*game_update_fn_t)(uint16_t frame_counter);
typedef void (*game_render_fn_t)(void);
typedef void (*game_music_tick_fn_t)(void);

/* ── Loop configuration ─────────────────────────────────────── */

typedef struct {
    video_mode_t video_mode;
    uint16_t raster_line;
    frame_rate_t frame_rate;
    uint8_t sprite_count;
    bool use_sound;
    game_music_tick_fn_t music_tick;
} game_config_t;

/**
 * Run the game loop forever.
 *
 * The loop order is:
 * 1. Wait for next frame IRQ
 * 2. Poll input
 * 3. Check stack guard
 * 4. update(frame_counter)
 * 5. render()
 */
void game_run(const game_config_t *config,
              game_init_fn_t init_fn,
              game_update_fn_t update_fn,
              game_render_fn_t render_fn);

/** Get the current frame counter from the raster IRQ system. */
uint16_t game_get_frame_counter(void);

#endif /* C64KIT_GAME_LOOP_H */
