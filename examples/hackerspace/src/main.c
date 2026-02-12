/**
 * Hackerspace Hero - C64 Minigame
 *
 * Collect electronic components while avoiding rogue soldering irons.
 * Built with c64kit.
 */
#include <c64kit/c64kit.h>

/* ---------- constants ---------- */

#define PLAY_LEFT   24u
#define PLAY_RIGHT  320u
#define PLAY_TOP    58u
#define PLAY_BOTTOM 228u

#define PLAYER_SPEED     2
#define ENEMY_BASE_SPEED 1
#define MAX_ENEMIES      5
#define INVULN_FRAMES    60
#define STARTING_LIVES   3

#define ITEMS_BASE       5
#define ITEMS_CAP        10
#define CHIP_POINTS      100
#define CAPACITOR_POINTS 500

/* sprite indices */
#define SPR_PLAYER  0
#define SPR_ITEM    1
#define SPR_ENEMY0  2
#define SPR_ENEMY1  3
#define SPR_ENEMY2  4
#define SPR_ENEMY3  5
#define SPR_ENEMY4  6

/* enemy types */
#define ENEMY_TYPE_IRON    0
#define ENEMY_TYPE_WIRE    1
#define ENEMY_TYPE_DRONE   2
#define ENEMY_TYPE_DREMEL  3

/* game states */
#define STATE_TITLE    0
#define STATE_PLAYING  1
#define STATE_GAMEOVER 2

/* ---------- sprite data ---------- */

static uint8_t g_player_spr[64] C64KIT_SPRITE_ALIGNED;
static uint8_t g_chip_spr[64] C64KIT_SPRITE_ALIGNED;
static uint8_t g_cap_spr[64] C64KIT_SPRITE_ALIGNED;
static uint8_t g_enemy_spr[64] C64KIT_SPRITE_ALIGNED;
static uint8_t g_wire_spr[64]   C64KIT_SPRITE_ALIGNED;
static uint8_t g_drone_spr[64]  C64KIT_SPRITE_ALIGNED;
static uint8_t g_dremel_spr[64] C64KIT_SPRITE_ALIGNED;

/* ---------- game state ---------- */

static uint8_t  g_state;
static uint16_t g_score;
static uint8_t  g_lives;
static uint8_t  g_level;
static uint8_t  g_items_collected;
static uint8_t  g_items_needed;
static uint8_t  g_active_enemies;
static uint8_t  g_invuln_timer;
static uint8_t  g_item_type;       /* 0 = chip, 1 = capacitor */
static bool     g_god_mode;        /* unlimited lives cheat */
static uint8_t  g_cheat_pos;       /* progress through S-U-D-O sequence */
static uint8_t  g_cheat_last_key;  /* last key index detected (0-3), or 0xFF for none */

/* player position (sprite coords) */
static uint16_t g_px;
static uint8_t  g_py;

/* item position */
static uint16_t g_ix;
static uint8_t  g_iy;

/* enemy positions and velocities */
static uint16_t g_ex[MAX_ENEMIES];
static uint8_t  g_ey[MAX_ENEMIES];
static int8_t   g_edx[MAX_ENEMIES];
static int8_t   g_edy[MAX_ENEMIES];
static uint8_t  g_enemy_type[MAX_ENEMIES];
static uint8_t  g_enemy_timer[MAX_ENEMIES]; /* per-enemy frame counter for behaviors */

/* ---------- music data ---------- */

static const sid_note_t g_melody[] = {
    NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5,
    NOTE_B4, NOTE_G4, NOTE_E4, NOTE_D4,
};

static const sid_note_t g_bass[] = {
    NOTE_C2, NOTE_C2, NOTE_G2, NOTE_G2,
    NOTE_A2, NOTE_A2, NOTE_F2, NOTE_G2,
};

static uint8_t g_melody_idx;
static uint8_t g_bass_idx;
static uint8_t g_music_counter;

/* ---------- SFX ---------- */

static const sfx_step_t g_collect_steps[] = {
    { .frequency = 8000,  .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x01,
      .ad = 0x09, .sr = 0x90, .duration_frames = 3 },
    { .frequency = 12000, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x01,
      .ad = 0x09, .sr = 0x90, .duration_frames = 3 },
    { .frequency = 16000, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x00,
      .ad = 0x09, .sr = 0x90, .duration_frames = 2 },
};

static const sfx_t g_collect_sfx = {
    .steps = g_collect_steps,
    .step_count = 3,
    .priority = 10,
    .voice = 2,
};

static const sfx_step_t g_hit_steps[] = {
    { .frequency = 4000, .pulse_width = 0, .ctrl = SID_WAVE_NOISE | 0x01,
      .ad = 0x00, .sr = 0x92, .duration_frames = 6 },
    { .frequency = 2000, .pulse_width = 0, .ctrl = SID_WAVE_NOISE | 0x01,
      .ad = 0x00, .sr = 0x82, .duration_frames = 6 },
};

static const sfx_t g_hit_sfx = {
    .steps = g_hit_steps,
    .step_count = 2,
    .priority = 15,
    .voice = 2,
};

static const sfx_step_t g_levelup_steps[] = {
    { .frequency = 0, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x01,
      .ad = 0x09, .sr = 0xA0, .duration_frames = 4 },
    { .frequency = 0, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x01,
      .ad = 0x09, .sr = 0xA0, .duration_frames = 4 },
    { .frequency = 0, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x01,
      .ad = 0x09, .sr = 0xA0, .duration_frames = 4 },
    { .frequency = 0, .pulse_width = 2048, .ctrl = SID_WAVE_PULSE | 0x00,
      .ad = 0x09, .sr = 0xA0, .duration_frames = 4 },
};

/* We'll set frequencies at init time via a writable copy */
static sfx_step_t g_levelup_steps_rw[4];

static sfx_t g_levelup_sfx = {
    .steps = g_levelup_steps_rw,
    .step_count = 4,
    .priority = 20,
    .voice = 2,
};

/* ---------- forward declarations ---------- */

static void title_init(void);
static void playing_init(void);
static void gameover_init(void);

/* ---------- helpers ---------- */

static void sprite_clear(uint8_t sprite[64]) {
    for (uint8_t i = 0; i < 64; ++i) {
        sprite[i] = 0;
    }
}

static void sprite_plot(uint8_t sprite[64], uint8_t x, uint8_t y) {
    uint16_t offset;
    if (x >= 24 || y >= 21) return;
    offset = (uint16_t)y * 3u + (uint16_t)(x >> 3);
    sprite[offset] |= (uint8_t)(1u << (7u - (x & 7u)));
}

static bool sprites_overlap(uint16_t ax, uint8_t ay, uint16_t bx, uint8_t by) {
    uint16_t dx = (ax > bx) ? (ax - bx) : (bx - ax);
    uint8_t  dy = (ay > by) ? (ay - by) : (by - ay);
    return (dx < 18 && dy < 18);
}

/** Read WASD/space or joystick port 2 via SDK ghosting-safe API. */
static joy_state_t read_input(void) {
    return input_get_joy_or_keys(JOY_PORT2,
        KEY_W_ROW, KEY_W_MASK,         /* up    */
        KEY_S_ROW, KEY_S_MASK,         /* down  */
        KEY_A_ROW, KEY_A_MASK,         /* left  */
        KEY_D_ROW, KEY_D_MASK,         /* right */
        KEY_SPACE_ROW, KEY_SPACE_MASK  /* fire  */
    );
}

/* ---------- sprite builders ---------- */

static void build_player_sprite(void) {
    sprite_clear(g_player_spr);
    /* head */
    for (uint8_t x = 10; x <= 13; ++x) {
        sprite_plot(g_player_spr, x, 1);
        sprite_plot(g_player_spr, x, 5);
    }
    for (uint8_t y = 2; y <= 4; ++y) {
        sprite_plot(g_player_spr, 10, y);
        sprite_plot(g_player_spr, 13, y);
    }
    /* eyes */
    sprite_plot(g_player_spr, 11, 3);
    sprite_plot(g_player_spr, 12, 3);
    /* body */
    for (uint8_t y = 6; y <= 13; ++y) {
        sprite_plot(g_player_spr, 11, y);
        sprite_plot(g_player_spr, 12, y);
    }
    /* arms */
    for (uint8_t x = 8; x <= 15; ++x) {
        sprite_plot(g_player_spr, x, 8);
    }
    /* legs */
    for (uint8_t y = 14; y <= 18; ++y) {
        sprite_plot(g_player_spr, 10, y);
        sprite_plot(g_player_spr, 13, y);
    }
    /* feet */
    sprite_plot(g_player_spr, 9, 18);
    sprite_plot(g_player_spr, 14, 18);
}

static void build_chip_sprite(void) {
    sprite_clear(g_chip_spr);
    /* IC body */
    for (uint8_t x = 8; x <= 15; ++x) {
        sprite_plot(g_chip_spr, x, 5);
        sprite_plot(g_chip_spr, x, 15);
    }
    for (uint8_t y = 5; y <= 15; ++y) {
        sprite_plot(g_chip_spr, 8, y);
        sprite_plot(g_chip_spr, 15, y);
    }
    /* notch at top */
    sprite_plot(g_chip_spr, 11, 5);
    sprite_plot(g_chip_spr, 12, 5);
    /* pins left */
    for (uint8_t y = 7; y <= 13; y += 2) {
        sprite_plot(g_chip_spr, 6, y);
        sprite_plot(g_chip_spr, 7, y);
    }
    /* pins right */
    for (uint8_t y = 7; y <= 13; y += 2) {
        sprite_plot(g_chip_spr, 16, y);
        sprite_plot(g_chip_spr, 17, y);
    }
}

static void build_cap_sprite(void) {
    sprite_clear(g_cap_spr);
    /* capacitor body: barrel shape */
    for (uint8_t x = 9; x <= 14; ++x) {
        sprite_plot(g_cap_spr, x, 4);
        sprite_plot(g_cap_spr, x, 16);
    }
    for (uint8_t y = 4; y <= 16; ++y) {
        sprite_plot(g_cap_spr, 9, y);
        sprite_plot(g_cap_spr, 14, y);
    }
    /* leads */
    for (uint8_t y = 1; y <= 3; ++y) {
        sprite_plot(g_cap_spr, 11, y);
    }
    for (uint8_t y = 17; y <= 19; ++y) {
        sprite_plot(g_cap_spr, 12, y);
    }
    /* + symbol */
    sprite_plot(g_cap_spr, 11, 8);
    sprite_plot(g_cap_spr, 12, 8);
    sprite_plot(g_cap_spr, 10, 9);
    sprite_plot(g_cap_spr, 11, 9);
    sprite_plot(g_cap_spr, 12, 9);
    sprite_plot(g_cap_spr, 13, 9);
    sprite_plot(g_cap_spr, 11, 10);
    sprite_plot(g_cap_spr, 12, 10);
}

static void build_enemy_sprite(void) {
    sprite_clear(g_enemy_spr);
    /* power cord dangling from top-right */
    sprite_plot(g_enemy_spr, 15, 0);
    sprite_plot(g_enemy_spr, 14, 1);
    /* handle top cap */
    for (uint8_t x = 9; x <= 14; ++x) {
        sprite_plot(g_enemy_spr, x, 2);
    }
    /* handle body with grip bands at rows 4 and 6 */
    for (uint8_t y = 3; y <= 7; ++y) {
        sprite_plot(g_enemy_spr, 8, y);    /* left wall */
        sprite_plot(g_enemy_spr, 15, y);   /* right wall */
        if (y == 4 || y == 6) {
            /* grip band: only edges visible (indent) */
            sprite_plot(g_enemy_spr, 9, y);
            sprite_plot(g_enemy_spr, 14, y);
        } else {
            /* solid fill */
            for (uint8_t x = 9; x <= 14; ++x) {
                sprite_plot(g_enemy_spr, x, y);
            }
        }
    }
    /* handle bottom cap */
    for (uint8_t x = 9; x <= 14; ++x) {
        sprite_plot(g_enemy_spr, x, 8);
    }
    /* collar / ferrule (wider than shaft to create visible step) */
    for (uint8_t x = 9; x <= 14; ++x) {
        sprite_plot(g_enemy_spr, x, 9);
        sprite_plot(g_enemy_spr, x, 10);
    }
    /* metal shaft */
    for (uint8_t y = 11; y <= 14; ++y) {
        sprite_plot(g_enemy_spr, 10, y);
        sprite_plot(g_enemy_spr, 11, y);
        sprite_plot(g_enemy_spr, 12, y);
        sprite_plot(g_enemy_spr, 13, y);
    }
    /* taper */
    sprite_plot(g_enemy_spr, 11, 15);
    sprite_plot(g_enemy_spr, 12, 15);
    sprite_plot(g_enemy_spr, 11, 16);
    sprite_plot(g_enemy_spr, 12, 16);
    /* pointed tip */
    sprite_plot(g_enemy_spr, 11, 17);
    /* heat glow: scattered sparks */
    sprite_plot(g_enemy_spr, 10, 18);
    sprite_plot(g_enemy_spr, 12, 18);
    sprite_plot(g_enemy_spr, 9, 19);
    sprite_plot(g_enemy_spr, 11, 19);
    sprite_plot(g_enemy_spr, 13, 19);
    sprite_plot(g_enemy_spr, 10, 20);
    sprite_plot(g_enemy_spr, 12, 20);
}

static void build_wire_sprite(void) {
    sprite_clear(g_wire_spr);
    /* vertical cable (2px wide) */
    for (uint8_t y = 0; y <= 5; ++y) {
        sprite_plot(g_wire_spr, 11, y);
        sprite_plot(g_wire_spr, 12, y);
    }
    /* zig-zag lightning bolt */
    sprite_plot(g_wire_spr, 11, 6);
    sprite_plot(g_wire_spr, 12, 6);
    sprite_plot(g_wire_spr, 10, 7);
    sprite_plot(g_wire_spr, 11, 7);
    sprite_plot(g_wire_spr, 9, 8);
    sprite_plot(g_wire_spr, 10, 8);
    sprite_plot(g_wire_spr, 10, 9);
    sprite_plot(g_wire_spr, 11, 9);
    sprite_plot(g_wire_spr, 12, 9);
    sprite_plot(g_wire_spr, 13, 10);
    sprite_plot(g_wire_spr, 14, 10);
    sprite_plot(g_wire_spr, 14, 11);
    sprite_plot(g_wire_spr, 13, 11);
    sprite_plot(g_wire_spr, 12, 12);
    sprite_plot(g_wire_spr, 13, 12);
    sprite_plot(g_wire_spr, 11, 13);
    sprite_plot(g_wire_spr, 12, 13);
    /* cable continues below bolt */
    for (uint8_t y = 14; y <= 18; ++y) {
        sprite_plot(g_wire_spr, 11, y);
        sprite_plot(g_wire_spr, 12, y);
    }
    /* spark dots at top */
    sprite_plot(g_wire_spr, 9, 1);
    sprite_plot(g_wire_spr, 14, 0);
    sprite_plot(g_wire_spr, 8, 3);
    /* spark dots at bottom */
    sprite_plot(g_wire_spr, 14, 17);
    sprite_plot(g_wire_spr, 9, 19);
    sprite_plot(g_wire_spr, 13, 20);
    sprite_plot(g_wire_spr, 10, 20);
}

static void build_drone_sprite(void) {
    sprite_clear(g_drone_spr);
    /* X-shaped frame: top-left to bottom-right diagonal */
    for (uint8_t i = 0; i <= 8; ++i) {
        sprite_plot(g_drone_spr, (uint8_t)(4 + i), (uint8_t)(4 + i));
    }
    /* top-right to bottom-left diagonal */
    for (uint8_t i = 0; i <= 8; ++i) {
        sprite_plot(g_drone_spr, (uint8_t)(20 - i), (uint8_t)(4 + i));
    }
    /* center body (3x3 block) */
    for (uint8_t y = 7; y <= 9; ++y) {
        for (uint8_t x = 11; x <= 13; ++x) {
            sprite_plot(g_drone_spr, x, y);
        }
    }
    /* camera dot */
    sprite_plot(g_drone_spr, 12, 10);
    /* propeller circles at four tips */
    /* top-left propeller */
    sprite_plot(g_drone_spr, 3, 3); sprite_plot(g_drone_spr, 4, 2);
    sprite_plot(g_drone_spr, 5, 2); sprite_plot(g_drone_spr, 6, 3);
    sprite_plot(g_drone_spr, 3, 5); sprite_plot(g_drone_spr, 6, 5);
    sprite_plot(g_drone_spr, 3, 4); sprite_plot(g_drone_spr, 6, 4);
    /* top-right propeller */
    sprite_plot(g_drone_spr, 18, 3); sprite_plot(g_drone_spr, 19, 2);
    sprite_plot(g_drone_spr, 20, 2); sprite_plot(g_drone_spr, 21, 3);
    sprite_plot(g_drone_spr, 18, 5); sprite_plot(g_drone_spr, 21, 5);
    sprite_plot(g_drone_spr, 18, 4); sprite_plot(g_drone_spr, 21, 4);
    /* bottom-left propeller */
    sprite_plot(g_drone_spr, 3, 11); sprite_plot(g_drone_spr, 4, 10);
    sprite_plot(g_drone_spr, 5, 10); sprite_plot(g_drone_spr, 6, 11);
    sprite_plot(g_drone_spr, 3, 13); sprite_plot(g_drone_spr, 6, 13);
    sprite_plot(g_drone_spr, 3, 12); sprite_plot(g_drone_spr, 6, 12);
    /* bottom-right propeller */
    sprite_plot(g_drone_spr, 18, 11); sprite_plot(g_drone_spr, 19, 10);
    sprite_plot(g_drone_spr, 20, 10); sprite_plot(g_drone_spr, 21, 11);
    sprite_plot(g_drone_spr, 18, 13); sprite_plot(g_drone_spr, 21, 13);
    sprite_plot(g_drone_spr, 18, 12); sprite_plot(g_drone_spr, 21, 12);
}

static void build_dremel_sprite(void) {
    sprite_clear(g_dremel_spr);
    /*
     * Circular saw blade -- thick filled ring with 12 aggressive teeth.
     * Center ~(11,10). The entire perimeter is jagged.
     */

    /* ---- filled ring (inner radius ~4, outer radius ~8) ---- */
    /* Draw filled circle radius 8 then cut out center later */
    /* Row 2:  cols 7-16 */
    for (uint8_t x = 7; x <= 16; ++x) sprite_plot(g_dremel_spr, x, 2);
    /* Row 3:  cols 5-18 */
    for (uint8_t x = 5; x <= 18; ++x) sprite_plot(g_dremel_spr, x, 3);
    /* Row 4:  cols 4-19 */
    for (uint8_t x = 4; x <= 19; ++x) sprite_plot(g_dremel_spr, x, 4);
    /* Rows 5-6: cols 3-20 */
    for (uint8_t y = 5; y <= 6; ++y)
        for (uint8_t x = 3; x <= 20; ++x) sprite_plot(g_dremel_spr, x, y);
    /* Rows 7-13: cols 3-20 */
    for (uint8_t y = 7; y <= 13; ++y)
        for (uint8_t x = 3; x <= 20; ++x) sprite_plot(g_dremel_spr, x, y);
    /* Rows 14-15: cols 3-20 */
    for (uint8_t y = 14; y <= 15; ++y)
        for (uint8_t x = 3; x <= 20; ++x) sprite_plot(g_dremel_spr, x, y);
    /* Row 16: cols 4-19 */
    for (uint8_t x = 4; x <= 19; ++x) sprite_plot(g_dremel_spr, x, 16);
    /* Row 17: cols 5-18 */
    for (uint8_t x = 5; x <= 18; ++x) sprite_plot(g_dremel_spr, x, 17);
    /* Row 18: cols 7-16 */
    for (uint8_t x = 7; x <= 16; ++x) sprite_plot(g_dremel_spr, x, 18);

    /* ---- 12 teeth around the perimeter ---- */

    /* N tooth */
    sprite_plot(g_dremel_spr, 10, 0); sprite_plot(g_dremel_spr, 11, 0);
    sprite_plot(g_dremel_spr, 12, 0); sprite_plot(g_dremel_spr, 13, 0);
    for (uint8_t x = 9; x <= 14; ++x) sprite_plot(g_dremel_spr, x, 1);

    /* NNE tooth */
    sprite_plot(g_dremel_spr, 17, 1); sprite_plot(g_dremel_spr, 18, 2);

    /* NE tooth */
    sprite_plot(g_dremel_spr, 20, 3); sprite_plot(g_dremel_spr, 21, 3);
    sprite_plot(g_dremel_spr, 21, 4);

    /* E upper tooth */
    sprite_plot(g_dremel_spr, 21, 6); sprite_plot(g_dremel_spr, 22, 7);
    sprite_plot(g_dremel_spr, 23, 7); sprite_plot(g_dremel_spr, 22, 8);

    /* E lower tooth */
    sprite_plot(g_dremel_spr, 22, 12); sprite_plot(g_dremel_spr, 23, 13);
    sprite_plot(g_dremel_spr, 22, 13); sprite_plot(g_dremel_spr, 21, 14);

    /* SE tooth */
    sprite_plot(g_dremel_spr, 21, 16); sprite_plot(g_dremel_spr, 20, 17);
    sprite_plot(g_dremel_spr, 21, 17);

    /* SSE tooth */
    sprite_plot(g_dremel_spr, 17, 19); sprite_plot(g_dremel_spr, 18, 18);

    /* S tooth */
    for (uint8_t x = 9; x <= 14; ++x) sprite_plot(g_dremel_spr, x, 19);
    sprite_plot(g_dremel_spr, 10, 20); sprite_plot(g_dremel_spr, 11, 20);
    sprite_plot(g_dremel_spr, 12, 20); sprite_plot(g_dremel_spr, 13, 20);

    /* SSW tooth */
    sprite_plot(g_dremel_spr, 6, 19); sprite_plot(g_dremel_spr, 5, 18);

    /* SW tooth */
    sprite_plot(g_dremel_spr, 2, 16); sprite_plot(g_dremel_spr, 3, 17);
    sprite_plot(g_dremel_spr, 2, 17);

    /* W lower tooth */
    sprite_plot(g_dremel_spr, 1, 12); sprite_plot(g_dremel_spr, 0, 13);
    sprite_plot(g_dremel_spr, 1, 13); sprite_plot(g_dremel_spr, 2, 14);

    /* W upper tooth */
    sprite_plot(g_dremel_spr, 2, 6);  sprite_plot(g_dremel_spr, 1, 7);
    sprite_plot(g_dremel_spr, 0, 7);  sprite_plot(g_dremel_spr, 1, 8);

    /* NW tooth */
    sprite_plot(g_dremel_spr, 2, 3);  sprite_plot(g_dremel_spr, 3, 3);
    sprite_plot(g_dremel_spr, 2, 4);

    /* NNW tooth */
    sprite_plot(g_dremel_spr, 6, 1);  sprite_plot(g_dremel_spr, 5, 2);

    /* ---- cut out center hole (clear inner circle radius ~4) ---- */
    /* Rows 7-13, cols 8-15 (inner disc) */
    for (uint8_t y = 7; y <= 13; ++y)
        for (uint8_t x = 8; x <= 15; ++x) g_dremel_spr[(uint16_t)y * 3u + (uint16_t)(x >> 3)] &= (uint8_t)~(1u << (7u - (x & 7u)));
    /* Rows 6,14: cols 9-14 */
    for (uint8_t x = 9; x <= 14; ++x) {
        g_dremel_spr[(uint16_t)6 * 3u + (uint16_t)(x >> 3)] &= (uint8_t)~(1u << (7u - (x & 7u)));
        g_dremel_spr[(uint16_t)14 * 3u + (uint16_t)(x >> 3)] &= (uint8_t)~(1u << (7u - (x & 7u)));
    }
    /* Rows 5,15: cols 10-13 */
    for (uint8_t x = 10; x <= 13; ++x) {
        g_dremel_spr[(uint16_t)5 * 3u + (uint16_t)(x >> 3)] &= (uint8_t)~(1u << (7u - (x & 7u)));
        g_dremel_spr[(uint16_t)15 * 3u + (uint16_t)(x >> 3)] &= (uint8_t)~(1u << (7u - (x & 7u)));
    }

    /* ---- axle dot in center ---- */
    sprite_plot(g_dremel_spr, 11, 10); sprite_plot(g_dremel_spr, 12, 10);
}

/* ---------- apply sprite configs ---------- */

static void apply_sprite(uint8_t idx, uint8_t *data, uint16_t x, uint8_t y,
                         c64_color_t color, bool enabled) {
    sprite_config_t cfg = {
        .index = idx,
        .data_address = (uint16_t)(uintptr_t)data,
        .screen_address = 0x0400,
        .x = x,
        .y = y,
        .color = color,
        .enabled = enabled,
        .multicolor = false,
        .expand_x = false,
        .expand_y = false,
        .behind_background = false,
    };
    (void)sprite_apply_config(&cfg);
}

/* ---------- game logic ---------- */

static void configure_enemy_sprite(uint8_t i) {
    uint8_t type = g_enemy_type[i];
    uint8_t *data;
    c64_color_t color;
    switch (type) {
    case ENEMY_TYPE_WIRE:   data = g_wire_spr;   color = C64_YELLOW; break;
    case ENEMY_TYPE_DRONE:  data = g_drone_spr;  color = C64_CYAN;   break;
    case ENEMY_TYPE_DREMEL: data = g_dremel_spr; color = C64_ORANGE; break;
    default:                data = g_enemy_spr;  color = C64_RED;    break;
    }
    uint8_t idx = (uint8_t)(SPR_ENEMY0 + i);
    sprite_set_color(idx, color);
    (void)sprite_set_data_address(idx, (uint16_t)(uintptr_t)data, 0x0400);
}

static void spawn_item(void) {
    /* random position within play area */
    uint8_t rx = rng_next8();
    uint8_t ry = rng_next8();
    g_ix = (uint16_t)(PLAY_LEFT + (rx % (uint8_t)((PLAY_RIGHT - PLAY_LEFT - 24u) >> 1u)) * 2u);
    g_iy = (uint8_t)(PLAY_TOP + (ry % (uint8_t)(PLAY_BOTTOM - PLAY_TOP - 21u)));

    /* 80% chip, 20% capacitor */
    g_item_type = (rng_next8() < 205) ? 0 : 1;

    if (g_item_type == 0) {
        sprite_set_color(SPR_ITEM, C64_YELLOW);
        (void)sprite_set_data_address(SPR_ITEM,
            (uint16_t)(uintptr_t)g_chip_spr, 0x0400);
    } else {
        sprite_set_color(SPR_ITEM, C64_CYAN);
        (void)sprite_set_data_address(SPR_ITEM,
            (uint16_t)(uintptr_t)g_cap_spr, 0x0400);
    }
    sprite_set_position(SPR_ITEM, g_ix, g_iy);
    sprite_enable(SPR_ITEM, true);
}

static void collect_item(void) {
    uint16_t pts = (g_item_type == 0) ? CHIP_POINTS : CAPACITOR_POINTS;
    g_score += pts;
    if (g_score > 65000u) g_score = 65000u;
    ++g_items_collected;
    (void)sfx_trigger(&g_collect_sfx);
    spawn_item();
}

static void player_hit(void) {
    if (g_invuln_timer > 0) return;
    if (!g_god_mode) --g_lives;
    g_invuln_timer = INVULN_FRAMES;
    (void)sfx_trigger(&g_hit_sfx);
}

static void advance_level(void) {
    ++g_level;
    g_items_collected = 0;
    g_items_needed = (uint8_t)(ITEMS_BASE + g_level - 1u);
    if (g_items_needed > ITEMS_CAP) g_items_needed = ITEMS_CAP;

    g_active_enemies = g_level;
    if (g_active_enemies > MAX_ENEMIES) g_active_enemies = MAX_ENEMIES;

    /* assign enemy types based on level:
     * L1: iron
     * L2: iron, wire
     * L3: iron, wire, drone
     * L4: iron, wire, drone, dremel
     * L5+: iron, wire, drone, dremel, iron
     */
    static const uint8_t type_table[MAX_ENEMIES] = {
        ENEMY_TYPE_IRON, ENEMY_TYPE_WIRE, ENEMY_TYPE_DRONE,
        ENEMY_TYPE_DREMEL, ENEMY_TYPE_IRON
    };
    for (uint8_t i = 0; i < MAX_ENEMIES; ++i) {
        g_enemy_type[i] = type_table[i];
        g_enemy_timer[i] = 0;
    }

    /* enable/disable and configure enemy sprites */
    for (uint8_t i = 0; i < MAX_ENEMIES; ++i) {
        bool active = i < g_active_enemies;
        sprite_enable((uint8_t)(SPR_ENEMY0 + i), active);
        if (active) {
            configure_enemy_sprite(i);
        }
    }

    (void)sfx_trigger(&g_levelup_sfx);
    spawn_item();
}

static void reset_game(void) {
    g_score = 0;
    g_lives = STARTING_LIVES;
    g_level = 0;
    g_items_collected = 0;
    g_invuln_timer = 0;

    /* player start position: center of play area */
    g_px = (uint16_t)((PLAY_LEFT + PLAY_RIGHT) / 2u);
    g_py = (uint8_t)((PLAY_TOP + PLAY_BOTTOM) / 2u);

    /* randomize enemy start positions */
    for (uint8_t i = 0; i < MAX_ENEMIES; ++i) {
        g_ex[i] = (uint16_t)(PLAY_LEFT + 40u + rng_next8() % 200u);
        g_ey[i] = (uint8_t)(PLAY_TOP + 20u + rng_next8() % 120u);
        g_edx[i] = (rng_next8() & 1) ? (int8_t)ENEMY_BASE_SPEED : (int8_t)-ENEMY_BASE_SPEED;
        g_edy[i] = (rng_next8() & 1) ? (int8_t)ENEMY_BASE_SPEED : (int8_t)-ENEMY_BASE_SPEED;
        g_enemy_type[i] = ENEMY_TYPE_IRON;
        g_enemy_timer[i] = 0;
    }

    advance_level();
}

/* ---------- enemy update ---------- */

static void clamp_enemy(uint8_t i, int16_t nx, int16_t ny) {
    if (nx < (int16_t)PLAY_LEFT) {
        nx = (int16_t)PLAY_LEFT;
        g_edx[i] = (int8_t)-g_edx[i];
    } else if (nx > (int16_t)(PLAY_RIGHT - 24u)) {
        nx = (int16_t)(PLAY_RIGHT - 24u);
        g_edx[i] = (int8_t)-g_edx[i];
    }
    if (ny < (int16_t)PLAY_TOP) {
        ny = (int16_t)PLAY_TOP;
        g_edy[i] = (int8_t)-g_edy[i];
    } else if (ny > (int16_t)(PLAY_BOTTOM - 21u)) {
        ny = (int16_t)(PLAY_BOTTOM - 21u);
        g_edy[i] = (int8_t)-g_edy[i];
    }
    g_ex[i] = (uint16_t)nx;
    g_ey[i] = (uint8_t)ny;
}

static void update_enemies(void) {
    uint8_t base_speed = ENEMY_BASE_SPEED;
    if (g_level >= 3) base_speed = 2;

    for (uint8_t i = 0; i < g_active_enemies; ++i) {
        uint8_t type = g_enemy_type[i];
        int16_t nx, ny;

        switch (type) {
        case ENEMY_TYPE_WIRE:
            /* erratic: random direction changes every 30-60 frames */
            ++g_enemy_timer[i];
            if (g_enemy_timer[i] > (uint8_t)(30u + (rng_next8() & 31u))) {
                g_enemy_timer[i] = 0;
                g_edx[i] = (rng_next8() & 1) ? (int8_t)base_speed : (int8_t)-base_speed;
                g_edy[i] = (rng_next8() & 1) ? (int8_t)base_speed : (int8_t)-base_speed;
            }
            nx = (int16_t)g_ex[i] + g_edx[i];
            ny = (int16_t)g_ey[i] + g_edy[i];
            break;

        case ENEMY_TYPE_DRONE: {
            /* pursuit: drift toward player position */
            int16_t dx = (int16_t)g_px - (int16_t)g_ex[i];
            int16_t dy = (int16_t)g_py - (int16_t)g_ey[i];
            if (dx > 0)      g_edx[i] = 1;
            else if (dx < 0) g_edx[i] = -1;
            else              g_edx[i] = 0;
            if (dy > 0)      g_edy[i] = 1;
            else if (dy < 0) g_edy[i] = -1;
            else              g_edy[i] = 0;
            nx = (int16_t)g_ex[i] + g_edx[i];
            ny = (int16_t)g_ey[i] + g_edy[i];
            break;
        }

        case ENEMY_TYPE_DREMEL: {
            /* fast linear bounce: 1.5x base speed (at least 2) */
            uint8_t fast = (uint8_t)(base_speed + (base_speed >> 1));
            if (fast < 2) fast = 2;
            nx = (int16_t)g_ex[i] + g_edx[i] * (int8_t)fast;
            ny = (int16_t)g_ey[i] + g_edy[i] * (int8_t)fast;
            break;
        }

        default: /* ENEMY_TYPE_IRON: linear bounce */
            nx = (int16_t)g_ex[i] + g_edx[i] * (int8_t)base_speed;
            ny = (int16_t)g_ey[i] + g_edy[i] * (int8_t)base_speed;
            break;
        }

        clamp_enemy(i, nx, ny);
        sprite_set_position((uint8_t)(SPR_ENEMY0 + i), g_ex[i], g_ey[i]);
    }
}

static void check_collisions(void) {
    /* player vs item */
    if (sprites_overlap(g_px, g_py, g_ix, g_iy)) {
        collect_item();
        if (g_items_collected >= g_items_needed) {
            advance_level();
        }
    }

    /* player vs enemies */
    for (uint8_t i = 0; i < g_active_enemies; ++i) {
        if (sprites_overlap(g_px, g_py, g_ex[i], g_ey[i])) {
            player_hit();
            break;
        }
    }
}

/* ---------- HUD ---------- */

static void draw_hud(void) {
    /* row 0: SCORE, LVL, LIVES */
    text_put_string(1, 0, "SCORE:", C64_LIGHT_GRAY);
    text_put_uint16(7, 0, g_score, C64_WHITE);

    text_put_string(16, 0, "LVL:", C64_LIGHT_GRAY);
    text_put_uint8(20, 0, g_level, C64_WHITE);

    if (g_god_mode) {
        text_put_string(30, 0, "ROOT:", C64_GREEN);
        text_put_string(35, 0, "YES", C64_GREEN);
    } else {
        text_put_string(28, 0, "LIVES:", C64_LIGHT_GRAY);
        text_put_uint8(34, 0, g_lives, C64_WHITE);
    }

    /* row 1: separator */
    for (uint8_t x = 0; x < 40; ++x) {
        text_put_code(x, 1, 64, C64_MEDIUM_GRAY);  /* horizontal line (screencode 64 = @) */
    }

    /* row 24: footer */
    text_put_string(1, 24, "HACKERSPACE HERO", C64_DARK_GRAY);
    text_put_string(30, 24, "C64KIT", C64_DARK_GRAY);
}

static void draw_playfield(void) {
    draw_hud();
}

/* ---------- title screen ---------- */

static void title_init(void) {
    /* disable all sprites */
    for (uint8_t i = 0; i < 7; ++i) {
        sprite_enable(i, false);
    }

    text_clear_screen(32, C64_BLACK);
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);

    text_put_string(8, 4, "HACKERSPACE HERO", C64_WHITE);
    text_put_string(6, 7, "COLLECT CHIPS AND CAPS", C64_LIGHT_GREEN);
    text_put_string(4, 9, "AVOID IRONS, WIRES, DRONES", C64_LIGHT_RED);
    text_put_string(8, 10, "AND SAW BLADES!", C64_LIGHT_RED);

    text_put_string(5, 13, "WASD + SPACE  OR  JOY 2", C64_YELLOW);

    text_put_string(5, 17, "PRESS FIRE/SPACE TO START", C64_CYAN);

    text_put_string(11, 22, "BUILT WITH C64KIT", C64_DARK_GRAY);
}

static void title_update(void) {
    /* S-U-D-O cheat code detection */
    static const uint8_t cheat_rows[4]  = { KEY_S_ROW, KEY_U_ROW, KEY_D_ROW, KEY_O_ROW };
    static const uint8_t cheat_masks[4] = { KEY_S_MASK, KEY_U_MASK, KEY_D_MASK, KEY_O_MASK };

    if (!g_god_mode) {
        /* detect which cheat key is currently pressed (if any) */
        uint8_t cur_key = 0xFF;
        for (uint8_t k = 0; k < 4; ++k) {
            if (input_key_pressed(cheat_rows[k], cheat_masks[k])) {
                cur_key = k;
                break;
            }
        }

        /* advance on key-down edge of the expected next key */
        if (cur_key != 0xFF && cur_key != g_cheat_last_key) {
            /* fresh key press */
            if (cur_key == g_cheat_pos) {
                ++g_cheat_pos;
                if (g_cheat_pos >= 4) {
                    g_god_mode = true;
                    vic_set_border_color(C64_GREEN);
                    text_put_string(7, 20, "# ROOT ACCESS GRANTED #", C64_GREEN);
                }
            } else {
                g_cheat_pos = 0;
            }
        }
        g_cheat_last_key = cur_key;
    }

    joy_state_t joy = read_input();
    if (joy.fire) {
        g_state = STATE_PLAYING;
        rng_seed(game_get_frame_counter());
        reset_game();
        playing_init();
    }
}

/* ---------- playing state ---------- */

static void playing_init(void) {
    text_clear_screen(32, C64_BLACK);
    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_BLACK);

    /* configure player sprite */
    apply_sprite(SPR_PLAYER, g_player_spr, g_px, g_py, C64_LIGHT_GREEN, true);

    /* configure item sprite (will be set properly by spawn_item) */
    apply_sprite(SPR_ITEM, g_chip_spr, g_ix, g_iy, C64_YELLOW, true);

    /* configure enemy sprites per type */
    for (uint8_t i = 0; i < MAX_ENEMIES; ++i) {
        bool active = i < g_active_enemies;
        apply_sprite((uint8_t)(SPR_ENEMY0 + i), g_enemy_spr,
                     g_ex[i], g_ey[i], C64_RED, active);
        if (active) {
            configure_enemy_sprite(i);
        }
    }

    draw_playfield();
}

static void playing_update(uint16_t frame_counter) {
    joy_state_t joy = read_input();

    /* player movement */
    int16_t nx = (int16_t)g_px;
    int16_t ny = (int16_t)g_py;

    if (joy.left)  nx -= PLAYER_SPEED;
    if (joy.right) nx += PLAYER_SPEED;
    if (joy.up)    ny -= PLAYER_SPEED;
    if (joy.down)  ny += PLAYER_SPEED;

    /* clamp to play area */
    if (nx < (int16_t)PLAY_LEFT) nx = (int16_t)PLAY_LEFT;
    if (nx > (int16_t)(PLAY_RIGHT - 24u)) nx = (int16_t)(PLAY_RIGHT - 24u);
    if (ny < (int16_t)PLAY_TOP)  ny = (int16_t)PLAY_TOP;
    if (ny > (int16_t)(PLAY_BOTTOM - 21u)) ny = (int16_t)(PLAY_BOTTOM - 21u);

    g_px = (uint16_t)nx;
    g_py = (uint8_t)ny;

    sprite_set_position(SPR_PLAYER, g_px, g_py);

    /* invulnerability flicker */
    if (g_invuln_timer > 0) {
        --g_invuln_timer;
        sprite_enable(SPR_PLAYER, (frame_counter & 3u) != 0);
    } else {
        sprite_enable(SPR_PLAYER, true);
    }

    update_enemies();
    check_collisions();

    /* check death */
    if (g_lives == 0) {
        g_state = STATE_GAMEOVER;
        gameover_init();
        return;
    }

    draw_hud();
}

/* ---------- game over ---------- */

static void gameover_init(void) {
    /* disable all sprites */
    for (uint8_t i = 0; i < 7; ++i) {
        sprite_enable(i, false);
    }

    text_clear_screen(32, C64_BLACK);
    vic_set_border_color(C64_RED);
    vic_set_bg_color(C64_BLACK);

    text_put_string(12, 6, "GAME OVER", C64_RED);

    text_put_string(11, 10, "FINAL SCORE:", C64_LIGHT_GRAY);
    text_put_uint16(24, 10, g_score, C64_WHITE);

    text_put_string(12, 12, "LEVEL:", C64_LIGHT_GRAY);
    text_put_uint8(19, 12, g_level, C64_WHITE);

    text_put_string(7, 17, "PRESS FIRE TO CONTINUE", C64_CYAN);
}

static uint8_t g_gameover_debounce;

static void gameover_update(void) {
    joy_state_t joy = read_input();

    /* debounce: wait for fire release, then press */
    if (g_gameover_debounce == 0) {
        if (!joy.fire) g_gameover_debounce = 1;
    } else {
        if (joy.fire) {
            g_state = STATE_TITLE;
            title_init();
        }
    }
}

/* ---------- music tick ---------- */

static void music_tick(void) {
    /* advance melody every 8 frames */
    if ((g_music_counter & 0x07u) == 0) {
        sid_voice_set_frequency(0, sid_voice_note_freq(g_melody[g_melody_idx]));
        g_melody_idx = (uint8_t)((g_melody_idx + 1u) % 8u);
    }
    /* advance bass every 12 frames */
    if ((g_music_counter % 12u) == 0) {
        sid_voice_set_frequency(1, sid_voice_note_freq(g_bass[g_bass_idx]));
        g_bass_idx = (uint8_t)((g_bass_idx + 1u) % 8u);
    }

    sfx_tick();
    ++g_music_counter;
}

/* ---------- core callbacks ---------- */

static void game_init(void) {
    /* build sprite graphics */
    build_player_sprite();
    build_chip_sprite();
    build_cap_sprite();
    build_enemy_sprite();
    build_wire_sprite();
    build_drone_sprite();
    build_dremel_sprite();

    /* init level-up SFX data (arpeggio: C5 E5 G5 C6) */
    for (uint8_t i = 0; i < 4; ++i) {
        g_levelup_steps_rw[i] = g_levelup_steps[i];
    }
    g_levelup_steps_rw[0].frequency = sid_voice_note_freq(NOTE_C5);
    g_levelup_steps_rw[1].frequency = sid_voice_note_freq(NOTE_E5);
    g_levelup_steps_rw[2].frequency = sid_voice_note_freq(NOTE_G5);
    g_levelup_steps_rw[3].frequency = sid_voice_note_freq(NOTE_C6);

    /* set up SID voices (matches working audio_demo pattern) */
    sid_voice_set_master_volume(15);

    {
        sid_voice_t lead = {
            .waveform = SID_WAVE_TRIANGLE,
            .attack = SID_ATTACK_8MS,
            .decay = SID_DECAY_72MS,
            .sustain = 8,
            .release = SID_RELEASE_300MS,
            .frequency = sid_voice_note_freq(NOTE_C4),
            .pulse_width = 2048,
        };
        sid_voice_play(0, &lead);
    }

    {
        sid_voice_t bass = {
            .waveform = SID_WAVE_SAWTOOTH,
            .attack = SID_ATTACK_24MS,
            .decay = SID_DECAY_114MS,
            .sustain = 5,
            .release = SID_RELEASE_300MS,
            .frequency = sid_voice_note_freq(NOTE_C3),
            .pulse_width = 0,
        };
        sid_voice_play(1, &bass);
    }

    {
        sid_filter_t filter = {
            .cutoff = 0x600,
            .resonance = 6,
            .mode = SID_FILTER_MODE_LOW_PASS,
            .route_voice1 = true,
            .route_voice2 = true,
            .route_voice3 = false,
        };
        sid_filter_apply(&filter);
    }

    sfx_init();
    sfx_set_default_voice(2);

    g_melody_idx = 0;
    g_bass_idx = 0;
    g_music_counter = 0;

    /* start at title */
    g_state = STATE_TITLE;
    g_gameover_debounce = 0;
    g_god_mode = false;
    g_cheat_pos = 0;
    g_cheat_last_key = 0xFF;
    title_init();
}

static void game_update(uint16_t frame_counter) {
    switch (g_state) {
    case STATE_TITLE:
        title_update();
        break;
    case STATE_PLAYING:
        playing_update(frame_counter);
        break;
    case STATE_GAMEOVER:
        gameover_update();
        break;
    }
}

static void game_render(void) {
    /* rendering is done inline in update for simplicity */
}

/* ---------- main ---------- */

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 7,
        .use_sound = true,
        .music_tick = music_tick,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
