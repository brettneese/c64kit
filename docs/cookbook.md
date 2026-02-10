# c64kit Cookbook

Task-oriented recipes. Each recipe is self-contained with the exact code needed.

---

## Display Text on Screen

```c
#include <c64kit/c64kit.h>

int main(void) {
    // Clear screen: fill with spaces (code 32), set all text to white
    text_clear_screen(32, C64_WHITE);

    // Write string at column 5, row 3
    text_put_string(5, 3, "HELLO WORLD", C64_YELLOW);

    // Write a single character
    text_put_char(10, 5, 'X', C64_RED);

    // Write a raw screen code (graphics characters)
    text_put_code(10, 7, 64, C64_CYAN);  // 64 = horizontal bar

    // Print numbers
    text_put_uint8(5, 9, 42, C64_WHITE);
    text_put_uint16(5, 11, 12345, C64_WHITE);

    for (;;) {}
    return 0;
}
```

Screen is 40 columns (x: 0-39) by 25 rows (y: 0-24).

---

## Set Up a Game Loop

```c
#include <c64kit/c64kit.h>

static void my_init(void) {
    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_BLACK);
    text_clear_screen(32, C64_WHITE);
    text_put_string(5, 1, "MY GAME", C64_WHITE);
}

static void my_update(uint16_t frame_counter) {
    // Game logic runs here, once per frame (50fps PAL)
}

static void my_render(void) {
    // Drawing runs here, after update
}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };
    game_run(&config, my_init, my_update, my_render);
    return 0;
}
```

`game_run()` never returns. It calls init once, then loops: wait for frame -> poll input -> update -> render.

---

## Read Joystick Input

```c
static void my_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);  // Most games use port 2

    if (joy.up)    { /* move up */ }
    if (joy.down)  { /* move down */ }
    if (joy.left)  { /* move left */ }
    if (joy.right) { /* move right */ }
    if (joy.fire)  { /* fire button */ }
}
```

Input is polled automatically by the game loop before `update()` is called. Use `JOY_PORT1` or `JOY_PORT2`.

---

## Add a Sprite

```c
// Declare 64-byte aligned sprite data
static uint8_t player_sprite[64] C64KIT_SPRITE_ALIGNED;

static void my_init(void) {
    // Build sprite data (24x21 pixels, 3 bytes per row)
    // Set pixels in the sprite array:
    // Each row = 3 bytes (24 bits). Bit 7 of byte 0 = leftmost pixel.
    for (uint8_t i = 0; i < 64; i++) player_sprite[i] = 0;
    player_sprite[0] = 0x18;  // Row 0: two pixels in center
    player_sprite[3] = 0x3C;  // Row 1: four pixels
    player_sprite[6] = 0x7E;  // Row 2: six pixels
    // ... etc

    // Configure and enable sprite 0
    sprite_config_t cfg = {
        .index = 0,
        .data_address = (uint16_t)(uintptr_t)player_sprite,
        .screen_address = 0x0400,
        .x = 160, .y = 100,
        .color = C64_WHITE,
        .enabled = true,
        .multicolor = false,
        .expand_x = false,
        .expand_y = false,
        .behind_background = false,
    };
    sprite_apply_config(&cfg);
}
```

Sprite coordinates: x = 0-511 (9-bit), y = 0-255. Visible area starts at approximately x=24, y=50.

---

## Move a Sprite

```c
static uint16_t px = 160;
static uint8_t py = 100;

static void my_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);

    if (joy.left  && px > 24)  px--;
    if (joy.right && px < 320) px++;
    if (joy.up    && py > 50)  py--;
    if (joy.down  && py < 229) py++;

    sprite_set_position(0, px, py);
}
```

---

## Animate a Sprite

```c
static uint8_t frame_a[64] C64KIT_SPRITE_ALIGNED;
static uint8_t frame_b[64] C64KIT_SPRITE_ALIGNED;
static uint16_t frame_addrs[2];
static sprite_animation_t anim;

static void my_init(void) {
    // Fill frame_a and frame_b with sprite data...

    frame_addrs[0] = (uint16_t)(uintptr_t)&frame_a[0];
    frame_addrs[1] = (uint16_t)(uintptr_t)&frame_b[0];

    sprite_anim_init(&anim, frame_addrs, 2, 6, SPRITE_ANIM_LOOP);
    // 2 frames, 6 ticks per frame, looping

    // Set up sprite 0 with first frame...
}

static void my_update(uint16_t frame_counter) {
    // Advance animation and update sprite data pointer
    uint16_t addr = sprite_anim_tick(&anim);
    sprite_set_data_address(0, addr, 0x0400);
}
```

Animation modes: `SPRITE_ANIM_ONCE` (stop on last), `SPRITE_ANIM_LOOP` (restart), `SPRITE_ANIM_PING_PONG` (reverse at ends).

---

## Use More Than 8 Sprites (Multiplexer)

```c
static uint8_t enemy_sprite[64] C64KIT_SPRITE_ALIGNED;

static void my_init(void) {
    // Build enemy_sprite data...

    // Reserve HW sprites 1-7 for multiplexer, keep 0 for player
    multiplexer_config_t mux = {
        .max_virtual_sprites = 16,
        .first_hardware_sprite = 1,
        .hardware_sprite_count = 7,
        .screen_address = 0x0400,
    };
    multiplexer_init(&mux);
}

static void my_update(uint16_t frame_counter) {
    multiplexer_clear();

    for (uint8_t i = 0; i < 16; i++) {
        virtual_sprite_t vs = {
            .x = enemy_positions[i].x,
            .y = enemy_positions[i].y,
            .data_address = (uint16_t)(uintptr_t)enemy_sprite,
            .color = C64_RED,
            .multicolor = false,
            .expand_x = false,
            .expand_y = false,
            .behind_background = false,
        };
        multiplexer_add(&vs);
    }

    multiplexer_begin_frame();
}
```

Up to 24 virtual sprites. Sprites sharing the same raster line are limited by available hardware sprites.

---

## Play a Sound Effect

```c
static const sfx_step_t jump_steps[] = {
    { .frequency = 8000,  .pulse_width = 2048,
      .ctrl = SID_WAVE_TRIANGLE | 0x01,
      .ad = 0x08, .sr = 0xA0, .duration_frames = 3 },
    { .frequency = 12000, .pulse_width = 2048,
      .ctrl = SID_WAVE_TRIANGLE | 0x01,
      .ad = 0x08, .sr = 0xA0, .duration_frames = 4 },
    { .frequency = 16000, .pulse_width = 2048,
      .ctrl = SID_WAVE_TRIANGLE | 0x01,
      .ad = 0x08, .sr = 0xA0, .duration_frames = 3 },
};

static const sfx_t jump_sfx = {
    .steps = jump_steps,
    .step_count = 3,
    .priority = 5,
    .voice = 2,      // Use SID voice 2
};

static void music_tick(void) {
    sfx_tick();  // Must be called every frame
}

static void my_init(void) {
    sid_voice_set_master_volume(15);
    sfx_init();
    sfx_set_default_voice(2);
}

// To trigger:
sfx_trigger(&jump_sfx);
```

SFX `.ctrl` field: waveform value OR'd with `0x01` (gate bit). `.ad` = `(attack << 4) | decay`. `.sr` = `(sustain << 4) | release`.

---

## Play Music with SID

```c
static const sid_note_t melody[] = {
    NOTE_C4, NOTE_E4, NOTE_G4, NOTE_B4,
    NOTE_C5, NOTE_G4, NOTE_E4, NOTE_D4,
};
static uint8_t note_idx = 0;
static uint8_t tick_count = 0;

static void music_tick(void) {
    // Change note every 8 ticks (at 50fps = ~6 notes/sec)
    if ((tick_count & 0x07) == 0) {
        sid_voice_set_frequency(0, sid_voice_note_freq(melody[note_idx]));
        note_idx = (note_idx + 1) % 8;
    }
    tick_count++;
}

static void my_init(void) {
    sid_voice_set_master_volume(15);

    sid_voice_t lead = {
        .waveform = SID_WAVE_PULSE,
        .attack = SID_ATTACK_8MS,
        .decay = SID_DECAY_114MS,
        .sustain = 6,
        .release = SID_RELEASE_300MS,
        .frequency = sid_voice_note_freq(NOTE_C4),
        .pulse_width = 2048,
    };
    sid_voice_play(0, &lead);
}

int main(void) {
    game_config_t config = {
        .use_sound = true,
        .music_tick = music_tick,
        // ... rest of config
    };
    game_run(&config, my_init, my_update, my_render);
    return 0;
}
```

---

## Use a Custom Character Set

```c
static uint8_t charset[C64KIT_CHARSET_BYTES] __attribute__((aligned(2048)));

static void my_init(void) {
    // Copy ROM charset to RAM (preserves standard characters)
    charset_copy_rom_to_ram((uint16_t)(uintptr_t)charset);

    // Modify character 64 with custom 8x8 glyph
    static const uint8_t diamond[8] = {
        0x10, 0x38, 0x7C, 0xFE, 0x7C, 0x38, 0x10, 0x00,
    };
    charset_set_char((uint16_t)(uintptr_t)charset, 64, diamond);

    // Switch VIC to use our custom charset
    charset_activate((uint16_t)(uintptr_t)charset, 0x0400, VIC_BANK_0, false);

    // Now screen code 64 displays our diamond
    text_put_code(20, 12, 64, C64_YELLOW);
}
```

Charset must be 2048-byte aligned. Each character is 8 bytes (8x8 pixels, one bit per pixel).

---

## Scroll the Screen

```c
static void my_init(void) {
    scroll_region_t region = {
        .x = 0, .y = 0,
        .width = 40, .height = 25,
    };
    scroll_set_region(&region);
    scroll_set_position(0, 0);
    scroll_apply();
}

static void my_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);

    if (joy.right) scroll_step_x(1);
    if (joy.left)  scroll_step_x(-1);
    if (joy.down)  scroll_step_y(1);
    if (joy.up)    scroll_step_y(-1);

    scroll_apply();
}
```

The scroll engine manages fine scrolling (0-7 pixel offsets) via VIC registers.

---

## Use a Tilemap

```c
#define MAP_W 80
#define MAP_H 50

static uint8_t tiles[MAP_W * MAP_H];
static uint8_t colors[MAP_W * MAP_H];
static uint8_t collision[MAP_W * MAP_H];
static tilemap_t map;
static uint16_t cam_x = 0;

static void my_init(void) {
    // Fill tile data
    for (uint16_t y = 0; y < MAP_H; y++) {
        for (uint16_t x = 0; x < MAP_W; x++) {
            uint16_t i = y * MAP_W + x;
            tiles[i] = (y > 40) ? 160 : 32;     // Ground or sky
            colors[i] = (y > 40) ? C64_GREEN : C64_LIGHT_BLUE;
            collision[i] = (y > 40) ? 1 : 0;
        }
    }
    tilemap_init(&map, MAP_W, MAP_H, tiles, colors, collision);
}

static void my_update(uint16_t frame_counter) {
    if (input_get_joy(JOY_PORT2).right) cam_x++;

    tilemap_render(&map, cam_x, 0,
                   0, 0, 40, 25,
                   C64KIT_SCREEN_RAM, COLOR_RAM);

    // Check collision at player's map position
    if (tilemap_collides(&map, player_map_x, player_map_y)) {
        // Hit solid tile
    }
}
```

---

## Use Fixed-Point Math for Smooth Movement

```c
static fixed8_t pos_x = 0;   // 8.8 fixed-point position
static fixed8_t vel_x = 0;

static void my_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);

    // Acceleration: add 0.25 per frame
    if (joy.right) vel_x += 64;     // 64 = 0.25 in 8.8
    if (joy.left)  vel_x -= 64;

    // Friction: multiply by 0.95 (~243/256)
    vel_x = fixed8_mul(vel_x, 243);

    // Apply velocity
    pos_x += vel_x;

    // Convert to screen position
    uint8_t screen_x = (uint8_t)fixed8_to_int(pos_x);
    sprite_set_position(0, (uint16_t)(screen_x + 24), 100);
}
```

8.8 format: `256` = 1.0, `128` = 0.5, `64` = 0.25. Use `fixed8_from_int()` for whole numbers.

---

## Generate Random Numbers

```c
static void my_init(void) {
    // Option A: Seed LFSR with frame counter for variety
    rng_seed(raster_get_frame_counter());

    // Option B: Use SID hardware noise
    rng_sid_init();  // Sets up voice 3 as noise source
}

static void my_update(uint16_t frame_counter) {
    // LFSR random (fast, deterministic if seeded the same)
    uint8_t random_x = rng_next8() % 40;
    uint8_t random_y = rng_next8() % 25;

    // SID noise (hardware, non-deterministic)
    uint8_t hw_random = rng_sid_noise();
}
```

`rng_sid_init()` uses voice 3 at max frequency with noise waveform. The voice output can be muted via the SID filter to avoid audible noise.

---

## Detect REU Hardware

```c
static void my_init(void) {
    reu_init();

    if (reu_detect()) {
        // REU available -- use for large data storage
        // Store 1000 bytes of screen to REU address 0
        reu_transfer_to_reu(0x0400, 0x00000, 1000);

        // Later, restore from REU
        reu_transfer_from_reu(0x0400, 0x00000, 1000);
    } else {
        // No REU -- use alternative approach
    }
}
```

The REU provides up to 16MB of additional RAM. VICE can emulate this. Most real C64s don't have one, so always provide a fallback.
