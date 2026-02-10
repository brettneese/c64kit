#include <c64kit/c64kit.h>

static const sid_note_t g_melody[] = {
    NOTE_C4, NOTE_E4, NOTE_G4, NOTE_B4,
    NOTE_C5, NOTE_G4, NOTE_E4, NOTE_D4,
};

static const sfx_step_t g_laser_steps[] = {
    { .frequency = 12000, .pulse_width = 1800, .ctrl = SID_WAVE_NOISE | 0x01, .ad = 0x11, .sr = 0x82, .duration_frames = 3 },
    { .frequency = 9000,  .pulse_width = 1200, .ctrl = SID_WAVE_NOISE | 0x01, .ad = 0x11, .sr = 0x82, .duration_frames = 3 },
    { .frequency = 5000,  .pulse_width = 900,  .ctrl = SID_WAVE_NOISE | 0x01, .ad = 0x11, .sr = 0x84, .duration_frames = 4 },
};

static const sfx_t g_laser = {
    .steps = g_laser_steps,
    .step_count = 3,
    .priority = 10,
    .voice = 2,
};

static uint8_t g_note_index = 0;
static uint8_t g_music_tick_counter = 0;
static uint8_t g_sfx_triggered = 0;
static uint8_t g_marker_written = 0;

static void music_tick(void) {
    if ((g_music_tick_counter & 0x07u) == 0) {
        sid_voice_set_frequency(0, sid_voice_note_freq(g_melody[g_note_index]));
        g_note_index = (uint8_t)((g_note_index + 1u) % (sizeof(g_melody) / sizeof(g_melody[0])));
    }

    music_player_tick();
    sfx_tick();
    ++g_music_tick_counter;
}

static void game_init(void) {
    sid_voice_t lead = {
        .waveform = SID_WAVE_TRIANGLE,
        .attack = SID_ATTACK_8MS,
        .decay = SID_DECAY_72MS,
        .sustain = 8,
        .release = SID_RELEASE_300MS,
        .frequency = sid_voice_note_freq(g_melody[0]),
        .pulse_width = 2048,
    };

    sid_voice_t bass = {
        .waveform = SID_WAVE_SAWTOOTH,
        .attack = SID_ATTACK_24MS,
        .decay = SID_DECAY_114MS,
        .sustain = 5,
        .release = SID_RELEASE_300MS,
        .frequency = sid_voice_note_freq(NOTE_C3),
        .pulse_width = 1800,
    };

    music_player_config_t player_cfg = {
        .load_address = 0,
        .init_address = 0,
        .play_address = 0,
        .song_count = 1,
    };

    sid_filter_t filter = {
        .cutoff = 0x600,
        .resonance = 6,
        .mode = SID_FILTER_MODE_LOW_PASS,
        .route_voice1 = true,
        .route_voice2 = true,
        .route_voice3 = false,
    };

    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_DARK_GRAY);
    text_clear_screen(32, C64_LIGHT_GRAY);
    text_put_string(2, 2, "PHASE 4 AUDIO DEMO", C64_WHITE);
    text_put_string(2, 4, "VOICE + SFX + PLAYER", C64_YELLOW);

    sid_voice_set_master_volume(15);
    sid_filter_apply(&filter);

    sid_voice_play(0, &lead);
    sid_voice_play(1, &bass);

    sfx_init();
    sfx_set_default_voice(2);

    music_player_init(&player_cfg);
    (void)music_player_start(0);
}

static void game_update(uint16_t frame_counter) {
    if (frame_counter >= 20 && !g_sfx_triggered) {
        g_sfx_triggered = 1;
        (void)sfx_trigger(&g_laser);
    }

    text_put_string(2, 20, "FRAME:", C64_CYAN);
    text_put_uint16(9, 20, frame_counter, C64_WHITE);

    text_put_string(2, 22, "SFX:", C64_CYAN);
    text_put_string(7, 22, sfx_is_active() ? "ON " : "OFF", C64_WHITE);

    if (!g_marker_written && frame_counter >= 24) {
        g_marker_written = 1;
        *(volatile uint8_t *)0xC301 = (uint8_t)(frame_counter & 0xFFu);
        *(volatile uint8_t *)0xC302 = g_music_tick_counter;
        *(volatile uint8_t *)0xC303 = g_sfx_triggered;
        *(volatile uint8_t *)0xC300 = 0x44;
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
        .use_sound = true,
        .music_tick = music_tick,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
