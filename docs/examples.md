# c64kit Examples

Annotated walkthrough of all 5 included examples. Each lives in `examples/<name>/` with `src/main.c` and `memory.toml`.

Build any example: `bun run toolchain/src/cli.ts build examples/<name>`
Run any example: `bun run toolchain/src/cli.ts run examples/<name>`

---

## hello_world - Static Text Display

**What it demonstrates**: Basic SDK usage, colors, text output.

```c
#include <c64kit/c64kit.h>

int main(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);

    text_put_string(10, 5, "C64KIT HELLO WORLD", C64_WHITE);
    text_put_string(7, 8, "LLM-FRIENDLY C64 DEVELOPMENT", C64_LIGHT_BLUE);

    // Draw a horizontal line using screen code 64
    for (uint8_t x = 5; x < 35; x++) {
        text_put_code(x, 10, 64, C64_CYAN);
    }

    text_put_string(4, 13, "NO MAGIC NUMBERS. NO RAW POKES.", C64_YELLOW);
    text_put_string(4, 15, "TYPED API FOR VIC-II, SID, CIA.", C64_YELLOW);
    text_put_string(4, 17, "COMPILED WITH LLVM-MOS.", C64_LIGHT_GREEN);

    for (;;) {}
    return 0;
}
```

**Key takeaways**:
- `#include <c64kit/c64kit.h>` for the full API
- `text_clear_screen(32, color)` fills screen with spaces (code 32) and sets all color RAM
- `text_put_string()` handles ASCII-to-screencode conversion
- `text_put_code()` writes raw screen codes (for graphics characters)
- The program must loop forever -- there's no OS to return to

---

## bouncing_ball - Game Loop & Input

**What it demonstrates**: `game_run()` framework, init/update/render separation, joystick input, frame counter.

```c
#include <c64kit/c64kit.h>

static uint8_t ball_x = 20, ball_y = 12;
static uint8_t prev_x = 20, prev_y = 12;
static int8_t vel_x = 1, vel_y = 1;

static void game_init(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);
    text_put_string(6, 1, "C64KIT PHASE 2: GAME LOOP", C64_WHITE);
    text_put_char(ball_x, ball_y, 'O', C64_WHITE);
}

static void game_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);

    prev_x = ball_x;
    prev_y = ball_y;

    if (joy.left)  vel_x = -1;
    if (joy.right) vel_x = 1;
    if (joy.up)    vel_y = -1;
    if (joy.down)  vel_y = 1;
    if (joy.fire)  { vel_x = -vel_x; vel_y = -vel_y; }

    // Bounce off boundaries
    int16_t nx = (int16_t)ball_x + vel_x;
    int16_t ny = (int16_t)ball_y + vel_y;
    if (nx < 0 || nx > 39) vel_x = -vel_x;
    if (ny < 6 || ny > 22) vel_y = -vel_y;
    ball_x = (uint8_t)((int16_t)ball_x + vel_x);
    ball_y = (uint8_t)((int16_t)ball_y + vel_y);

    text_put_string(1, 0, "FRAME:", C64_CYAN);
    text_put_uint16(8, 0, frame_counter, C64_WHITE);
}

static void game_render(void) {
    text_put_char(prev_x, prev_y, ' ', C64_LIGHT_BLUE);  // Erase old
    text_put_char(ball_x, ball_y, 'O', C64_WHITE);        // Draw new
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
```

**Key takeaways**:
- `game_run()` takes config + 3 callbacks: init, update, render
- `input_get_joy(JOY_PORT2)` returns a `joy_state_t` with bool fields
- Input is polled automatically by the game loop before `update()`
- `frame_counter` increments each frame (50fps PAL)
- Erase-then-draw pattern avoids full screen clear (much faster)
- `.raster_line = 251` triggers the frame IRQ after the visible area

---

## graphics_demo - Sprites, Charset, Animation, Multiplexer

**What it demonstrates**: Custom charset, hardware sprites, sprite animation, software multiplexer for 12+ sprites.

Key patterns from this example:

### Custom Character Set
```c
static uint8_t g_charset_ram[C64KIT_CHARSET_BYTES] __attribute__((aligned(2048)));

// Copy ROM charset to RAM, modify one char, activate
charset_copy_rom_to_ram((uint16_t)(uintptr_t)g_charset_ram);
charset_set_char((uint16_t)(uintptr_t)g_charset_ram, 64, glyph);
charset_activate((uint16_t)(uintptr_t)g_charset_ram, 0x0400, VIC_BANK_0, false);
```

### Sprite Setup
```c
static uint8_t my_sprite[64] C64KIT_SPRITE_ALIGNED;

sprite_config_t cfg = {
    .index = 0,
    .data_address = (uint16_t)(uintptr_t)my_sprite,
    .screen_address = 0x0400,
    .x = 120, .y = 90,
    .color = C64_WHITE,
    .enabled = true,
    .multicolor = false,
    .expand_x = false, .expand_y = false,
    .behind_background = false,
};
sprite_apply_config(&cfg);
```

### Sprite Animation
```c
static uint16_t frame_addrs[2];
static sprite_animation_t anim;

frame_addrs[0] = (uint16_t)(uintptr_t)&frames[0][0];
frame_addrs[1] = (uint16_t)(uintptr_t)&frames[1][0];
sprite_anim_init(&anim, frame_addrs, 2, 6, SPRITE_ANIM_PING_PONG);

// In update: advance animation and update sprite pointer
sprite_set_data_address(0, sprite_anim_tick(&anim), 0x0400);
```

### Software Multiplexer (>8 sprites)
```c
multiplexer_config_t mux_cfg = {
    .max_virtual_sprites = 12,
    .first_hardware_sprite = 1,  // Reserve sprite 0 for player
    .hardware_sprite_count = 7,
    .screen_address = 0x0400,
};
multiplexer_init(&mux_cfg);

// Each frame:
multiplexer_clear();
for (uint8_t i = 0; i < 12; i++) {
    virtual_sprite_t s = { .x = ..., .y = ..., .data_address = ..., .color = ... };
    multiplexer_add(&s);
}
multiplexer_begin_frame();
```

**Key takeaways**:
- Sprite data arrays must be `C64KIT_SPRITE_ALIGNED` (64-byte aligned)
- Cast addresses with `(uint16_t)(uintptr_t)` for data_address fields
- Multiplexer uses a subset of hardware sprites, so you can reserve some for direct control
- Call `multiplexer_clear()` + `multiplexer_add()` + `multiplexer_begin_frame()` every frame

---

## audio_demo - SID Voices, Filters, SFX

**What it demonstrates**: SID voice abstraction, filter routing, SFX engine, music player integration.

Key patterns:

### Voice Setup with Filtering
```c
sid_voice_set_master_volume(15);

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

sid_filter_t filter = {
    .cutoff = 0x600,
    .resonance = 6,
    .mode = SID_FILTER_MODE_LOW_PASS,
    .route_voice1 = true,
    .route_voice2 = true,
    .route_voice3 = false,
};
sid_filter_apply(&filter);
```

### Sound Effects
```c
static const sfx_step_t laser_steps[] = {
    { .frequency = 12000, .pulse_width = 1800,
      .ctrl = SID_WAVE_NOISE | 0x01,  // Waveform + gate on
      .ad = 0x11, .sr = 0x82, .duration_frames = 3 },
    { .frequency = 9000,  .pulse_width = 1200,
      .ctrl = SID_WAVE_NOISE | 0x01,
      .ad = 0x11, .sr = 0x82, .duration_frames = 3 },
    { .frequency = 5000,  .pulse_width = 900,
      .ctrl = SID_WAVE_NOISE | 0x01,
      .ad = 0x11, .sr = 0x84, .duration_frames = 4 },
};

static const sfx_t laser = {
    .steps = laser_steps, .step_count = 3,
    .priority = 10, .voice = 2,
};

// In init:
sfx_init();
sfx_set_default_voice(2);

// To play:
sfx_trigger(&laser);
```

### Music Tick Callback
```c
static void music_tick(void) {
    // Advance melody
    if ((tick_counter & 0x07) == 0) {
        sid_voice_set_frequency(0, sid_voice_note_freq(melody[note_index]));
        note_index = (note_index + 1) % melody_length;
    }
    music_player_tick();
    sfx_tick();
    ++tick_counter;
}

// In game_config:
game_config_t config = {
    .use_sound = true,
    .music_tick = music_tick,  // Called once per frame
    // ...
};
```

**Key takeaways**:
- Use `sid_voice_t` (not `sid_voice_config_t`) with `sid_voice_play()` for the higher-level API
- `sid_voice_note_freq()` converts note enums to SID frequency values
- SFX engine uses raw register values for `.ctrl`, `.ad`, `.sr` (lower-level than voice API)
- `.ctrl` field: waveform OR'd with `0x01` for gate on
- `.ad` byte: high nybble = attack, low nybble = decay
- `.sr` byte: high nybble = sustain, low nybble = release
- Set `.use_sound = true` and provide `.music_tick` callback in game config

---

## advanced_demo - Tilemap, Scrolling, Banking, REU

**What it demonstrates**: Tile maps, scroll engine, cartridge banking, REU detection.

Key patterns:

### Tilemap Setup
```c
#define MAP_W 64
#define MAP_H 32

static uint8_t tiles[MAP_W * MAP_H];
static uint8_t colors[MAP_W * MAP_H];
static uint8_t collision[MAP_W * MAP_H];
static tilemap_t map;

// Fill tile/color/collision arrays, then:
tilemap_init(&map, MAP_W, MAP_H, tiles, colors, collision);
```

### Tilemap Rendering
```c
tilemap_render(&map,
    camera_x,             // Map X offset
    0,                    // Map Y offset
    0, 0,                 // Screen position (top-left)
    40, 24,               // Viewport size (columns, rows)
    C64KIT_SCREEN_RAM,    // Screen RAM pointer
    COLOR_RAM);           // Color RAM (from llvm-mos)
```

### Scroll Engine
```c
scroll_region_t region = { .x = 0, .y = 0, .width = 40, .height = 25 };
scroll_set_region(&region);
scroll_set_position(0, 0);
scroll_apply();
```

### Banking & REU
```c
banking_set_cartridge_mode(BANKING_CART_8K);
banking_set_cartridge_bank(0);

reu_init();
if (reu_detect()) {
    // REU is available
    reu_transfer_to_reu(0x0400, 0x00000, 1000);   // Backup screen to REU
    reu_transfer_from_reu(0x0400, 0x00000, 1000);  // Restore from REU
}
```

**Key takeaways**:
- Tilemap data is flat arrays: `tiles[y * width + x]`
- `tilemap_render()` copies a viewport of the map to screen RAM + color RAM
- `C64KIT_SCREEN_RAM` is the default screen pointer ($0400)
- `COLOR_RAM` comes from the llvm-mos SDK (always $D800)
- `reu_detect()` returns false in standard VICE without REU enabled
- Banking functions are no-ops on standard hardware (useful for cartridge/REU targets)
