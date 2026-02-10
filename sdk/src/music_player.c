/**
 * c64kit - SID music player wrapper implementation
 */
#include <c64kit/music/player.h>

static music_player_config_t g_config = {0};
static bool g_playing = false;
static bool g_paused = false;

typedef void (*sid_play_fn_t)(void);
typedef void (*sid_init_fn_t)(uint8_t song);

static sid_play_fn_t music_play_fn(void) {
    if (g_config.play_address == 0) {
        return 0;
    }
    return (sid_play_fn_t)(uintptr_t)g_config.play_address;
}

static sid_init_fn_t music_init_fn(void) {
    if (g_config.init_address == 0) {
        return 0;
    }
    return (sid_init_fn_t)(uintptr_t)g_config.init_address;
}

void music_player_init(const music_player_config_t *config) {
    if (!config) {
        return;
    }
    g_config = *config;
    g_playing = false;
    g_paused = false;
}

bool music_player_start(uint8_t song_index) {
    sid_init_fn_t init_fn;

    if (g_config.song_count > 0 && song_index >= g_config.song_count) {
        return false;
    }

    init_fn = music_init_fn();
    if (init_fn) {
        init_fn(song_index);
    }

    g_playing = true;
    g_paused = false;
    return true;
}

void music_player_tick(void) {
    sid_play_fn_t play_fn;

    if (!g_playing || g_paused) {
        return;
    }

    play_fn = music_play_fn();
    if (play_fn) {
        play_fn();
    }
}

void music_player_pause(void) {
    g_paused = true;
}

void music_player_resume(void) {
    if (g_playing) {
        g_paused = false;
    }
}

void music_player_stop(void) {
    g_playing = false;
    g_paused = false;
}

bool music_player_is_playing(void) {
    return g_playing && !g_paused;
}
