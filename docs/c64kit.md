# c64kit Reference

c64kit is a typed C SDK for Commodore 64 game development. It wraps llvm-mos with safe abstractions over VIC-II, SID, and CIA hardware. No magic numbers, no raw POKEs.

## Build & Run

```bash
bun run toolchain/src/cli.ts build <project-path>   # Compile to .prg
bun run toolchain/src/cli.ts run <project-path>      # Build + run in VICE
```

## Minimal Hello World

```c
#include <c64kit/c64kit.h>

int main(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);
    text_put_string(10, 5, "HELLO WORLD", C64_WHITE);
    for (;;) {}
    return 0;
}
```

## Project Structure

```
my_game/
  src/main.c        # Entry point
  memory.toml       # Optional memory layout config
```

## Colors (`c64_color_t`)

| Value | Name             | Value | Name             |
|-------|------------------|-------|------------------|
| 0     | C64_BLACK        | 8     | C64_ORANGE       |
| 1     | C64_WHITE        | 9     | C64_BROWN        |
| 2     | C64_RED          | 10    | C64_LIGHT_RED    |
| 3     | C64_CYAN         | 11    | C64_DARK_GRAY    |
| 4     | C64_PURPLE       | 12    | C64_MEDIUM_GRAY  |
| 5     | C64_GREEN        | 13    | C64_LIGHT_GREEN  |
| 6     | C64_BLUE         | 14    | C64_LIGHT_BLUE   |
| 7     | C64_YELLOW       | 15    | C64_LIGHT_GRAY   |

## VIC-II Display (`hw/vic.h`)

```c
vic_set_border_color(c64_color_t color);
vic_set_bg_color(c64_color_t color);
vic_set_bg_color_1/2/3(c64_color_t color);  // Multicolor/ECM backgrounds
vic_get_border_color(void) -> c64_color_t;
vic_get_bg_color(void) -> c64_color_t;
vic_set_display_enabled(uint8_t enabled);
vic_set_25_rows(uint8_t enabled);
vic_set_40_columns(uint8_t enabled);
vic_get_rasterline(void) -> uint16_t;
vic_set_raster_irq(uint16_t line);
vic_enable_raster_irq(void);
vic_ack_raster_irq(void);
vic_configure(const vic_config_t *cfg);
vic_set_xscroll(uint8_t pixels);   // 0-7
vic_set_yscroll(uint8_t pixels);   // 0-7
```

**vic_config_t**: `{ screen_address, charset_address, bank (VIC_BANK_0..3), mode }`

**vic_mode_t**: `VIC_MODE_TEXT`, `VIC_MODE_MULTICOLOR_TEXT`, `VIC_MODE_BITMAP_HIRES`, `VIC_MODE_BITMAP_MULTI`, `VIC_MODE_ECM`

**vic_bank_t**: `VIC_BANK_0` ($0000), `VIC_BANK_1` ($4000), `VIC_BANK_2` ($8000), `VIC_BANK_3` ($C000)

## SID Audio (`hw/sid.h`)

```c
sid_play_voice(uint8_t voice, const sid_voice_config_t *cfg);  // voice 0-2
sid_stop_voice(uint8_t voice);
sid_set_volume(uint8_t volume);   // 0-15
sid_silence(void);
sid_note_freq(sid_note_t note) -> uint16_t;  // Lookup table
```

**sid_voice_config_t**: `{ waveform, attack, decay, sustain (0-15), release, frequency, pulse_width (0-4095) }`

**sid_waveform_t**: `SID_WAVE_TRIANGLE` (0x10), `SID_WAVE_SAWTOOTH` (0x20), `SID_WAVE_PULSE` (0x40), `SID_WAVE_NOISE` (0x80)

**Notes** (`sid_note_t`): `NOTE_C0` through `NOTE_B7` (96 notes). Use `sid_note_freq(NOTE_C4)` to get the SID frequency register value.

**Attack**: `SID_ATTACK_2MS` .. `SID_ATTACK_8S` (16 values)
**Decay**: `SID_DECAY_6MS` .. `SID_DECAY_24S` (16 values)
**Release**: `SID_RELEASE_6MS` .. `SID_RELEASE_24S` (16 values)

## CIA / Input (`hw/cia.h`)

```c
cia_read_joy(joy_port_t port) -> joy_state_t;   // JOY_PORT1 or JOY_PORT2
cia_scan_key(uint8_t row, uint8_t mask) -> uint8_t;
cia1_set_timer_a(uint16_t cycles);               // One-shot
cia1_set_timer_a_continuous(uint16_t cycles);
cia2_disable_nmi(void);
```

**joy_state_t**: `{ bool up, down, left, right, fire; uint8_t raw; }`

## Text Output (`gfx/text.h`)

```c
text_put_char(uint8_t x, uint8_t y, char c, c64_color_t color);
text_put_code(uint8_t x, uint8_t y, uint8_t code, c64_color_t color);  // Screen code
text_put_string(uint8_t x, uint8_t y, const char *str, c64_color_t color);
text_clear_screen(uint8_t fill_code, c64_color_t color);  // 32 = space
text_put_uint8(uint8_t x, uint8_t y, uint8_t val, c64_color_t color);
text_put_uint16(uint8_t x, uint8_t y, uint16_t val, c64_color_t color);
text_ascii_to_screencode(char c) -> uint8_t;
```

Screen is 40x25. x: 0-39, y: 0-24. Screen RAM at $0400, Color RAM at $D800.

## Game Loop (`game/loop.h`)

```c
game_run(const game_config_t *config, game_init_fn_t init, game_update_fn_t update, game_render_fn_t render);
game_get_frame_counter(void) -> uint16_t;
```

**game_config_t**:
```c
{
    .video_mode = VIDEO_MODE_TEXT,
    .raster_line = 251,           // IRQ trigger line
    .frame_rate = FRAME_RATE_PAL_50HZ,  // or FRAME_RATE_NTSC_60HZ
    .sprite_count = 0,            // Hardware sprites to reserve
    .use_sound = false,
    .music_tick = NULL,           // Called once per frame for audio
}
```

**Callbacks**:
- `void init(void)` - Called once at startup
- `void update(uint16_t frame_counter)` - Called once per frame, do game logic
- `void render(void)` - Called once per frame after update, do drawing

## Input Polling (`game/input.h`)

```c
input_init(void);
input_poll(void);                                  // Called automatically by game loop
input_get_joy(joy_port_t port) -> joy_state_t;
input_get_key_row(uint8_t row) -> uint8_t;         // Active high
input_key_pressed(uint8_t row, uint8_t col_mask) -> bool;
```

## Sprites (`sprites/sprite.h`)

```c
sprite_apply_config(const sprite_config_t *config) -> bool;
sprite_enable(uint8_t index, bool enabled);
sprite_set_position(uint8_t index, uint16_t x, uint8_t y);
sprite_set_color(uint8_t index, c64_color_t color);
sprite_set_data_address(uint8_t index, uint16_t data_address, uint16_t screen_address) -> bool;
sprite_set_multicolor(uint8_t index, bool enabled);
sprite_set_expand_x/y(uint8_t index, bool enabled);
sprite_set_priority_behind_bg(uint8_t index, bool behind);
sprite_set_multicolor_shared(c64_color_t color0, c64_color_t color1);
sprite_get_collision_mask(void) -> uint8_t;
sprite_get_bg_collision_mask(void) -> uint8_t;
sprite_poll_collisions(sprite_collision_fn_t callback);
```

**sprite_config_t**: `{ index, data_address, screen_address, x, y, color, enabled, multicolor, expand_x, expand_y, behind_background }`

Sprite data: 64 bytes, must be 64-byte aligned. Use `C64KIT_SPRITE_ALIGNED` attribute.
Pointer: `data_address / 64`, stored at `screen_address + 0x03F8 + index`.

## Sprite Multiplexer (`sprites/multiplexer.h`)

Display more than 8 sprites using software multiplexing (max 24 virtual).

```c
multiplexer_init(const multiplexer_config_t *config);
multiplexer_clear(void);
multiplexer_add(const virtual_sprite_t *sprite) -> bool;
multiplexer_sort_by_y(void);
multiplexer_begin_frame(void);
multiplexer_apply(void);
multiplexer_count(void) -> uint8_t;
```

**multiplexer_config_t**: `{ max_virtual_sprites, first_hardware_sprite, hardware_sprite_count, screen_address }`

**virtual_sprite_t**: `{ x, y, data_address, color, multicolor, expand_x, expand_y, behind_background }`

## Sprite Animation (`sprites/animation.h`)

```c
sprite_anim_init(sprite_animation_t *anim, const uint16_t *frames, uint8_t frame_count, uint8_t ticks_per_frame, sprite_anim_mode_t mode);
sprite_anim_tick(sprite_animation_t *anim) -> uint16_t;     // Returns current frame data address
sprite_anim_current_frame(const sprite_animation_t *anim) -> uint16_t;
sprite_anim_reset(sprite_animation_t *anim);
```

**sprite_anim_mode_t**: `SPRITE_ANIM_ONCE`, `SPRITE_ANIM_LOOP`, `SPRITE_ANIM_PING_PONG`

`frames` array contains data addresses of each animation frame.

## SID Voice Abstraction (`music/voice.h`)

```c
sid_voice_play(uint8_t voice, const sid_voice_t *config);
sid_voice_stop(uint8_t voice);
sid_voice_set_frequency(uint8_t voice, uint16_t frequency);
sid_voice_note_freq(sid_note_t note) -> uint16_t;
sid_voice_set_master_volume(uint8_t volume);  // 0-15
sid_filter_apply(const sid_filter_t *filter);
```

**sid_voice_t**: `{ waveform, attack, decay, sustain, release, frequency, pulse_width }`

**sid_filter_t**: `{ cutoff (0-2047), resonance (0-15), mode, route_voice1/2/3 }`

**sid_filter_mode_t**: `SID_FILTER_MODE_LOW_PASS` (0x10), `SID_FILTER_MODE_BAND_PASS` (0x20), `SID_FILTER_MODE_HIGH_PASS` (0x40)

## Sound Effects (`music/sfx.h`)

```c
sfx_init(void);
sfx_set_default_voice(uint8_t voice);
sfx_trigger(const sfx_t *effect) -> bool;
sfx_tick(void);           // Call once per frame (or in music_tick callback)
sfx_is_active(void) -> bool;
sfx_current_priority(void) -> uint8_t;
```

**sfx_t**: `{ steps, step_count, priority, voice }`
**sfx_step_t**: `{ frequency, pulse_width, ctrl, ad, sr, duration_frames }`

## Music Player (`music/player.h`)

```c
music_player_init(const music_player_config_t *config);
music_player_start(uint8_t song_index) -> bool;
music_player_tick(void);   // Call once per frame
music_player_pause(void);
music_player_resume(void);
music_player_stop(void);
music_player_is_playing(void) -> bool;
```

**music_player_config_t**: `{ load_address, init_address, play_address, song_count }`

## Character Sets (`gfx/charset.h`)

```c
charset_copy_rom_to_ram(uint16_t destination_address) -> bool;
charset_load(const uint8_t *data, uint16_t length, uint16_t destination_address);
charset_set_char(uint16_t charset_base, uint8_t char_index, const uint8_t glyph[8]);
charset_activate(uint16_t charset_address, uint16_t screen_address, vic_bank_t bank, bool multicolor_text);
```

`C64KIT_CHARSET_BYTES` = 2048 (full charset size).

## Bitmap Mode (`gfx/bitmap.h`)

```c
bitmap_enable(const bitmap_config_t *config);
bitmap_disable(void);
bitmap_load(const uint8_t *bitmap_data, uint16_t bitmap_size, uint16_t bitmap_address,
            const uint8_t *screen_data, uint16_t screen_size, uint16_t screen_address,
            const uint8_t *color_data, uint16_t color_size);
```

**bitmap_config_t**: `{ mode (BITMAP_MODE_HIRES/BITMAP_MODE_MULTICOLOR), bitmap_address, screen_address, bank }`

## Scrolling (`gfx/scroll.h`)

```c
scroll_set_region(const scroll_region_t *region);
scroll_set_position(uint16_t x_pixels, uint16_t y_pixels);
scroll_step_x(int8_t delta);
scroll_step_y(int8_t delta);
scroll_apply(void);
scroll_get_x(void) -> uint16_t;
scroll_get_y(void) -> uint16_t;
```

**scroll_region_t**: `{ x, y, width, height }`

## Tile Maps (`gfx/tilemap.h`)

```c
tilemap_init(tilemap_t *map, uint16_t width, uint16_t height,
             const uint8_t *tiles, const uint8_t *colors, const uint8_t *collision);
tilemap_get_tile(const tilemap_t *map, uint16_t x, uint16_t y) -> uint8_t;
tilemap_collides(const tilemap_t *map, uint16_t x, uint16_t y) -> bool;
tilemap_render(const tilemap_t *map, uint16_t map_x, uint16_t map_y,
               uint8_t screen_x, uint8_t screen_y, uint8_t width, uint8_t height,
               volatile uint8_t *screen_ram, volatile uint8_t *color_ram);
```

**tilemap_t**: `{ width, height, tiles, colors, collision }`

## Memory Layout (`mem/layout.h`)

| Address  | Name                  | Notes                              |
|----------|-----------------------|------------------------------------|
| $0001    | C64_PROCESSOR_PORT    | Memory banking control             |
| $0002-FF | Zero page             | SDK: $02-$0F, User: $10-$8F       |
| $0100-1FF| Stack                 | 256 bytes                          |
| $0400    | C64_DEFAULT_SCREEN    | Default screen RAM (1000 bytes)    |
| $07F8    | C64_SPRITE_PTR_BASE   | Sprite pointers (8 bytes)          |
| $A000    | C64_BASIC_ROM_START   | BASIC ROM (can be banked out)      |
| $D000    | C64_VIC_BASE          | VIC-II registers                   |
| $D400    | C64_SID_BASE          | SID registers                      |
| $D800    | C64_COLOR_RAM         | Color RAM (always here)            |
| $DC00    | C64_CIA1_BASE         | CIA1 (keyboard, joystick, IRQ)     |
| $DD00    | C64_CIA2_BASE         | CIA2 (VIC bank, serial, NMI)       |
| $E000    | C64_KERNAL_ROM_START  | Kernal ROM                         |

```c
mem_bank_out_basic(void);    // Reclaim $A000-$BFFF as RAM
mem_bank_out_roms(void);     // Reclaim BASIC + Kernal (keep I/O)
mem_bank_default(void);      // Restore default
C64_SPRITE_PTR(addr)         // Macro: addr / 64
```

## Zero Page (`mem/zeropage.h`)

SDK: $02-$0F (internal). User: $10-$8F (128 bytes).

```c
ZP_VAR(uint8_t, my_counter, 0x10);   // Declare ZP variable
ZP_PTR(my_ptr, 0x12);                // Declare 16-bit ZP pointer (2 bytes)
```

## Banking (`mem/banking.h`)

```c
banking_set_cartridge_mode(banking_cart_mode_t mode);  // BANKING_CART_8K, BANKING_CART_16K
banking_get_cartridge_mode(void) -> banking_cart_mode_t;
banking_set_cartridge_bank(uint8_t bank);
banking_get_cartridge_bank(void) -> uint8_t;
banking_set_reu_bank(uint16_t bank);
banking_get_reu_bank(void) -> uint16_t;
```

## REU (`mem/reu.h`)

```c
reu_detect(void) -> bool;
reu_init(void);
reu_transfer_to_reu(uint16_t c64_addr, uint32_t reu_addr, uint16_t length) -> bool;
reu_transfer_from_reu(uint16_t c64_addr, uint32_t reu_addr, uint16_t length) -> bool;
```

## Fixed-Point Math (`math/fixed.h`)

**8.8 format** (`fixed8_t` = `int16_t`):
```c
fixed8_from_int(int8_t val) -> fixed8_t;
fixed8_to_int(fixed8_t val) -> int8_t;
fixed8_mul(fixed8_t a, fixed8_t b) -> fixed8_t;
fixed8_div(fixed8_t a, fixed8_t b) -> fixed8_t;
FIXED8_ONE   // 256
FIXED8_HALF  // 128
```

**16.16 format** (`fixed16_t` = `int32_t`):
```c
fixed16_from_int(int16_t val) -> fixed16_t;
fixed16_to_int(fixed16_t val) -> int16_t;
FIXED16_ONE   // 65536
FIXED16_HALF  // 32768
```

## Random Numbers (`math/random.h`)

```c
rng_seed(uint16_t seed);
rng_next8(void) -> uint8_t;        // Galois LFSR
rng_next16(void) -> uint16_t;
rng_sid_init(void);                 // Init SID voice 3 as noise source
rng_sid_noise(void) -> uint8_t;     // Read SID noise register
```

## Raster IRQ (`game/raster.h`)

```c
raster_init(uint16_t raster_line, raster_frame_fn_t frame_fn);
raster_shutdown(void);
raster_set_target_line(uint16_t line);
raster_get_target_line(void) -> uint16_t;
raster_consume_frame_flag(void) -> uint8_t;
raster_get_frame_counter(void) -> uint16_t;
raster_get_last_irq_line(void) -> uint16_t;
raster_set_line_callback(raster_line_fn_t line_fn);
```

## Stack Guard (`game/stack_guard.h`)

```c
stack_guard_init(void);
stack_guard_check(void) -> bool;   // Returns true if canary intact
```

## Game Loop Pattern

```c
#include <c64kit/c64kit.h>

static void my_init(void) {
    vic_set_border_color(C64_BLACK);
    vic_set_bg_color(C64_BLACK);
    text_clear_screen(32, C64_WHITE);
}

static void my_update(uint16_t frame) {
    joy_state_t joy = input_get_joy(JOY_PORT2);
    // game logic here
}

static void my_render(void) {
    // draw here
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

## Sprite Pattern

```c
static uint8_t my_sprite[64] C64KIT_SPRITE_ALIGNED;

// In init:
sprite_config_t cfg = {
    .index = 0,
    .data_address = (uint16_t)(uintptr_t)my_sprite,
    .screen_address = 0x0400,
    .x = 160, .y = 100,
    .color = C64_WHITE,
    .enabled = true,
    .multicolor = false,
    .expand_x = false, .expand_y = false,
    .behind_background = false,
};
sprite_apply_config(&cfg);

// In update:
sprite_set_position(0, new_x, new_y);
```

## Audio Pattern

```c
// In init:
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

// Change note:
sid_voice_set_frequency(0, sid_voice_note_freq(NOTE_E4));

// Stop:
sid_voice_stop(0);
```

## Top 10 Hardware Gotchas

1. **VIC bank rule**: Screen, charset, and sprite data must all be in the same 16KB VIC bank.
2. **Sprite alignment**: Sprite data must be 64-byte aligned. Use `C64KIT_SPRITE_ALIGNED`.
3. **Sprite pointer**: `data_address / 64`, stored at `screen_address + $03F8 + index`.
4. **SID frequency is NOT Hz**: Use `sid_note_freq()` or `sid_voice_note_freq()` lookup.
5. **Color RAM is fixed**: Always at $D800, regardless of VIC bank setting.
6. **Screen codes != ASCII**: Uppercase A-Z = screen codes 1-26. Use `text_put_string()` which converts automatically.
7. **No floating point**: Use `fixed8_t` (8.8) or `fixed16_t` (16.16) from `math/fixed.h`.
8. **PAL raster lines**: 0-311 (312 total). Visible area ends ~line 251.
9. **Max 8 hardware sprites**: Use the multiplexer for more (up to 24 virtual).
10. **Bank out BASIC**: Call `mem_bank_out_basic()` to reclaim $A000-$BFFF as 8KB RAM.
