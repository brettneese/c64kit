# c64kit API Reference

Complete reference for all public types and functions. Organized by module.

---

## hw/colors.h - Color Constants

### c64_color_t

Enum of all 16 C64 colors:

```c
C64_BLACK       = 0     C64_ORANGE      = 8
C64_WHITE       = 1     C64_BROWN       = 9
C64_RED         = 2     C64_LIGHT_RED   = 10
C64_CYAN        = 3     C64_DARK_GRAY   = 11
C64_PURPLE      = 4     C64_MEDIUM_GRAY = 12
C64_GREEN       = 5     C64_LIGHT_GREEN = 13
C64_BLUE        = 6     C64_LIGHT_BLUE  = 14
C64_YELLOW      = 7     C64_LIGHT_GRAY  = 15
```

---

## hw/vic.h - VIC-II Display Controller

### Types

**vic_mode_t** - Video mode selection:
- `VIC_MODE_TEXT` (0) - Standard 40x25 character mode
- `VIC_MODE_MULTICOLOR_TEXT` (1) - Multicolor character mode (4 colors per cell, halved horizontal resolution)
- `VIC_MODE_BITMAP_HIRES` (2) - Hi-res bitmap 320x200
- `VIC_MODE_BITMAP_MULTI` (3) - Multicolor bitmap 160x200
- `VIC_MODE_ECM` (4) - Extended color mode (4 background colors)

**vic_bank_t** - VIC-II 16KB bank selection:
- `VIC_BANK_0` (0) - $0000-$3FFF (default)
- `VIC_BANK_1` (1) - $4000-$7FFF
- `VIC_BANK_2` (2) - $8000-$BFFF
- `VIC_BANK_3` (3) - $C000-$FFFF

**vic_config_t**:
```c
typedef struct {
    uint16_t screen_address;  // Must be 1KB aligned, within VIC bank
    uint16_t charset_address; // Must be 2KB aligned, within VIC bank
    vic_bank_t bank;
    vic_mode_t mode;
} vic_config_t;
```

### Functions

#### Border & Background

| Function | Description |
|----------|-------------|
| `void vic_set_border_color(c64_color_t color)` | Set border color |
| `void vic_set_bg_color(c64_color_t color)` | Set main background color |
| `void vic_set_bg_color_1(c64_color_t color)` | Set background color 1 (multicolor/ECM) |
| `void vic_set_bg_color_2(c64_color_t color)` | Set background color 2 (multicolor/ECM) |
| `void vic_set_bg_color_3(c64_color_t color)` | Set background color 3 (ECM) |
| `c64_color_t vic_get_border_color(void)` | Read current border color |
| `c64_color_t vic_get_bg_color(void)` | Read current background color |

#### Screen Control

| Function | Description |
|----------|-------------|
| `void vic_set_display_enabled(uint8_t enabled)` | Enable/disable entire display |
| `void vic_set_25_rows(uint8_t enabled)` | Set 25-row mode (default) vs 24-row |
| `void vic_set_40_columns(uint8_t enabled)` | Set 40-column mode (default) vs 38-column |

#### Raster

| Function | Description |
|----------|-------------|
| `uint16_t vic_get_rasterline(void)` | Current raster line (0-311 PAL, 0-262 NTSC) |
| `void vic_set_raster_irq(uint16_t line)` | Set raster line for IRQ trigger |
| `void vic_enable_raster_irq(void)` | Enable raster interrupt |
| `void vic_ack_raster_irq(void)` | Acknowledge raster IRQ (call in ISR) |

#### Configuration

| Function | Description |
|----------|-------------|
| `void vic_configure(const vic_config_t *cfg)` | Set VIC bank, screen, charset, and video mode |
| `void vic_set_xscroll(uint8_t pixels)` | Fine X scroll, 0-7 pixels |
| `void vic_set_yscroll(uint8_t pixels)` | Fine Y scroll, 0-7 pixels |

---

## hw/sid.h - SID Sound Chip

### Types

**sid_waveform_t**:
- `SID_WAVE_TRIANGLE` (0x10)
- `SID_WAVE_SAWTOOTH` (0x20)
- `SID_WAVE_PULSE` (0x40)
- `SID_WAVE_NOISE` (0x80)

**sid_attack_t**: `SID_ATTACK_2MS` (0) through `SID_ATTACK_8S` (15)

| Value | Enum | Time |
|-------|------|------|
| 0 | SID_ATTACK_2MS | 2ms |
| 1 | SID_ATTACK_8MS | 8ms |
| 2 | SID_ATTACK_16MS | 16ms |
| 3 | SID_ATTACK_24MS | 24ms |
| 4 | SID_ATTACK_38MS | 38ms |
| 5 | SID_ATTACK_56MS | 56ms |
| 6 | SID_ATTACK_68MS | 68ms |
| 7 | SID_ATTACK_80MS | 80ms |
| 8 | SID_ATTACK_100MS | 100ms |
| 9 | SID_ATTACK_250MS | 250ms |
| 10 | SID_ATTACK_500MS | 500ms |
| 11 | SID_ATTACK_800MS | 800ms |
| 12 | SID_ATTACK_1S | 1s |
| 13 | SID_ATTACK_3S | 3s |
| 14 | SID_ATTACK_5S | 5s |
| 15 | SID_ATTACK_8S | 8s |

**sid_decay_t**: `SID_DECAY_6MS` (0) through `SID_DECAY_24S` (15)

| Value | Enum | Time |
|-------|------|------|
| 0 | SID_DECAY_6MS | 6ms |
| 1 | SID_DECAY_24MS | 24ms |
| 2 | SID_DECAY_48MS | 48ms |
| 3 | SID_DECAY_72MS | 72ms |
| 4 | SID_DECAY_114MS | 114ms |
| 5 | SID_DECAY_168MS | 168ms |
| 6 | SID_DECAY_204MS | 204ms |
| 7 | SID_DECAY_240MS | 240ms |
| 8 | SID_DECAY_300MS | 300ms |
| 9 | SID_DECAY_750MS | 750ms |
| 10 | SID_DECAY_1500MS | 1500ms |
| 11 | SID_DECAY_2400MS | 2400ms |
| 12 | SID_DECAY_3S | 3s |
| 13 | SID_DECAY_9S | 9s |
| 14 | SID_DECAY_15S | 15s |
| 15 | SID_DECAY_24S | 24s |

**sid_release_t**: Same timing as decay. `SID_RELEASE_6MS` (0) through `SID_RELEASE_24S` (15).

**sid_note_t**: Musical note enum. `NOTE_C0` through `NOTE_B7` (96 notes total, `NOTE_COUNT` = 96). Format: `NOTE_<name><octave>`. Sharps use `S`: `NOTE_CS4` = C#4, `NOTE_FS3` = F#3.

**sid_voice_config_t**:
```c
typedef struct {
    sid_waveform_t waveform;
    sid_attack_t   attack;
    sid_decay_t    decay;
    uint8_t        sustain;      // 0-15
    sid_release_t  release;
    uint16_t       frequency;    // Use sid_note_freq()
    uint16_t       pulse_width;  // 0-4095, only for pulse waveform
} sid_voice_config_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `uint16_t sid_note_freq(sid_note_t note)` | Get SID frequency register value for a musical note |
| `void sid_play_voice(uint8_t voice, const sid_voice_config_t *cfg)` | Play voice 0-2 with config (sets ADSR, freq, waveform, gate on) |
| `void sid_stop_voice(uint8_t voice)` | Gate off voice (allows release phase) |
| `void sid_set_volume(uint8_t volume)` | Set master volume 0-15 |
| `void sid_silence(void)` | All voices off, volume 0 |

### Data

`extern const uint16_t sid_freq_table[NOTE_COUNT]` - PAL frequency lookup table for all 96 notes.

---

## hw/cia.h - CIA Chips (Input, Timers)

### Types

**joy_port_t**: `JOY_PORT1` (1), `JOY_PORT2` (2). Also: `JOY_PORT_1`, `JOY_PORT_2` (aliases).

**joy_state_t**:
```c
typedef struct {
    bool up, down, left, right, fire;
    uint8_t raw;  // Raw register value
} joy_state_t;
```

**cia_timer_t**: `CIA_TIMER_A` (0), `CIA_TIMER_B` (1).

### Functions

| Function | Description |
|----------|-------------|
| `joy_state_t cia_read_joy(joy_port_t port)` | Read joystick (note: port 2 = CIA1 port A, port 1 = CIA1 port B) |
| `uint8_t cia_scan_key(uint8_t row, uint8_t mask)` | Scan keyboard matrix. Returns nonzero if key pressed |
| `void cia1_set_timer_a(uint16_t cycles)` | Start CIA1 timer A, one-shot mode |
| `void cia1_set_timer_a_continuous(uint16_t cycles)` | Start CIA1 timer A, continuous mode |
| `void cia2_disable_nmi(void)` | Disable all CIA2 NMI sources |

---

## gfx/text.h - Text Output

### Constants

- `C64KIT_SCREEN_RAM` - `(volatile uint8_t *)0x0400`
- `C64KIT_SCREEN_WIDTH` - 40
- `C64KIT_SCREEN_HEIGHT` - 25

### Functions

| Function | Description |
|----------|-------------|
| `uint8_t text_ascii_to_screencode(char c)` | Convert ASCII character to C64 screen code |
| `void text_put_char(uint8_t x, uint8_t y, char c, c64_color_t color)` | Write ASCII char at position with color |
| `void text_put_code(uint8_t x, uint8_t y, uint8_t code, c64_color_t color)` | Write raw screen code at position |
| `void text_put_string(uint8_t x, uint8_t y, const char *str, c64_color_t color)` | Write null-terminated string (auto ASCII-to-screencode) |
| `void text_clear_screen(uint8_t fill_code, c64_color_t color)` | Fill entire screen. Use 32 (space) to clear |
| `void text_put_uint8(uint8_t x, uint8_t y, uint8_t val, c64_color_t color)` | Print 8-bit decimal number |
| `void text_put_uint16(uint8_t x, uint8_t y, uint16_t val, c64_color_t color)` | Print 16-bit decimal number |

---

## gfx/charset.h - Custom Character Sets

### Constants

- `C64KIT_CHARSET_BYTES` - 2048 (full charset = 256 chars x 8 bytes)

### Functions

| Function | Description |
|----------|-------------|
| `bool charset_copy_rom_to_ram(uint16_t dest)` | Copy character ROM to RAM for modification |
| `void charset_load(const uint8_t *data, uint16_t length, uint16_t dest)` | Load charset data to address |
| `void charset_set_char(uint16_t base, uint8_t index, const uint8_t glyph[8])` | Modify a single character (8 bytes) |
| `void charset_activate(uint16_t charset_addr, uint16_t screen_addr, vic_bank_t bank, bool multicolor)` | Switch VIC to use custom charset |

---

## gfx/bitmap.h - Bitmap Mode

### Types

**bitmap_mode_t**: `BITMAP_MODE_HIRES` (0), `BITMAP_MODE_MULTICOLOR` (1)

**bitmap_config_t**:
```c
typedef struct {
    bitmap_mode_t mode;
    uint16_t bitmap_address;   // 8KB bitmap data
    uint16_t screen_address;   // Cell color info
    vic_bank_t bank;
} bitmap_config_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void bitmap_enable(const bitmap_config_t *config)` | Switch to bitmap mode |
| `void bitmap_disable(void)` | Return to text mode |
| `void bitmap_load(...)` | Load bitmap data, screen data, and color data to their addresses |

`bitmap_load` full signature:
```c
void bitmap_load(const uint8_t *bitmap_data, uint16_t bitmap_size, uint16_t bitmap_address,
                 const uint8_t *screen_data, uint16_t screen_size, uint16_t screen_address,
                 const uint8_t *color_data, uint16_t color_size);
```

---

## gfx/scroll.h - Scroll Engine

### Types

**scroll_region_t**:
```c
typedef struct {
    uint8_t x, y, width, height;
} scroll_region_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void scroll_set_region(const scroll_region_t *region)` | Define scrollable area |
| `void scroll_set_position(uint16_t x_pixels, uint16_t y_pixels)` | Set absolute scroll position |
| `void scroll_step_x(int8_t delta)` | Increment X scroll by delta |
| `void scroll_step_y(int8_t delta)` | Increment Y scroll by delta |
| `void scroll_apply(void)` | Apply scroll values to hardware |
| `uint16_t scroll_get_x(void)` | Get current X scroll position |
| `uint16_t scroll_get_y(void)` | Get current Y scroll position |

---

## gfx/tilemap.h - Tile Maps

### Types

**tilemap_t**:
```c
typedef struct {
    uint16_t width, height;
    const uint8_t *tiles;
    const uint8_t *colors;
    const uint8_t *collision;
} tilemap_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void tilemap_init(tilemap_t *map, uint16_t w, uint16_t h, const uint8_t *tiles, const uint8_t *colors, const uint8_t *collision)` | Initialize tilemap |
| `uint8_t tilemap_get_tile(const tilemap_t *map, uint16_t x, uint16_t y)` | Get tile value at position |
| `bool tilemap_collides(const tilemap_t *map, uint16_t x, uint16_t y)` | Check collision at position |
| `void tilemap_render(const tilemap_t *map, uint16_t map_x, uint16_t map_y, uint8_t screen_x, uint8_t screen_y, uint8_t w, uint8_t h, volatile uint8_t *screen_ram, volatile uint8_t *color_ram)` | Render tilemap region to screen |

---

## game/loop.h - Game Loop

### Types

**video_mode_t**: `VIDEO_MODE_TEXT` (0)

**frame_rate_t**: `FRAME_RATE_PAL_50HZ` (50), `FRAME_RATE_NTSC_60HZ` (60)

**Callback types**:
- `typedef void (*game_init_fn_t)(void)`
- `typedef void (*game_update_fn_t)(uint16_t frame_counter)`
- `typedef void (*game_render_fn_t)(void)`
- `typedef void (*game_music_tick_fn_t)(void)`

**game_config_t**:
```c
typedef struct {
    video_mode_t video_mode;
    uint16_t raster_line;              // Typically 251 (after visible area)
    frame_rate_t frame_rate;
    uint8_t sprite_count;              // Hardware sprites to manage
    bool use_sound;
    game_music_tick_fn_t music_tick;   // Per-frame audio callback (or NULL)
} game_config_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void game_run(const game_config_t *config, game_init_fn_t init, game_update_fn_t update, game_render_fn_t render)` | Start the game loop (never returns) |
| `uint16_t game_get_frame_counter(void)` | Read the current frame counter |

---

## game/input.h - Input Polling

### Keyboard Defines (KEY_*)

Common key positions as `KEY_<name>_ROW` / `KEY_<name>_MASK` pairs:

| Key | ROW | MASK | Matrix Position |
|-----|-----|------|-----------------|
| W | 1 | 0x02 | Row 1, Col 1 |
| A | 1 | 0x04 | Row 1, Col 2 |
| S | 1 | 0x20 | Row 1, Col 5 |
| D | 2 | 0x04 | Row 2, Col 2 |
| Q | 7 | 0x40 | Row 7, Col 6 |
| E | 1 | 0x40 | Row 1, Col 6 |
| Z | 1 | 0x10 | Row 1, Col 4 |
| X | 2 | 0x80 | Row 2, Col 7 |
| C | 2 | 0x10 | Row 2, Col 4 |
| SPACE | 7 | 0x10 | Row 7, Col 4 |
| RETURN | 0 | 0x02 | Row 0, Col 1 |
| LSHIFT | 1 | 0x80 | Row 1, Col 7 |
| RSHIFT | 6 | 0x10 | Row 6, Col 4 |
| F1 | 0 | 0x10 | Row 0, Col 4 |
| F3 | 0 | 0x20 | Row 0, Col 5 |
| F5 | 0 | 0x40 | Row 0, Col 6 |
| F7 | 0 | 0x08 | Row 0, Col 3 |
| 0-9 | varies | varies | See header |
| CRSR_DOWN | 0 | 0x80 | Row 0, Col 7 |
| CRSR_RIGHT | 0 | 0x04 | Row 0, Col 2 |
| RUNSTOP | 7 | 0x80 | Row 7, Col 7 |

### Functions

| Function | Description |
|----------|-------------|
| `void input_init(void)` | Initialize input system |
| `void input_poll(void)` | Poll joystick + keyboard (called automatically by game loop) |
| `joy_state_t input_get_joy(joy_port_t port)` | Get cached joystick state (see ghosting warning below) |
| `uint8_t input_get_key_row(uint8_t row)` | Get keyboard matrix row (active high) |
| `bool input_key_pressed(uint8_t row, uint8_t column_mask)` | Check specific key |
| `joy_state_t input_get_joy_or_keys(joy_port_t port, ...)` | Ghosting-safe unified keyboard/joystick input (see below) |

### CIA1 Ghosting Warning

CIA1 port A is shared between joystick port 2 and keyboard row selection. If you read both joystick and keyboard in the same frame, pressed keys can ghost through to the joystick reading (e.g. 'W' at row 1 may appear as joy2 "down").

**Solution**: Use `input_get_joy_or_keys()` which checks mapped keys first and only falls back to joystick if no keys are pressed:

```c
joy_state_t joy = input_get_joy_or_keys(JOY_PORT2,
    KEY_W_ROW, KEY_W_MASK,         // up
    KEY_S_ROW, KEY_S_MASK,         // down
    KEY_A_ROW, KEY_A_MASK,         // left
    KEY_D_ROW, KEY_D_MASK,         // right
    KEY_SPACE_ROW, KEY_SPACE_MASK  // fire
);
```

---

## game/raster.h - Raster IRQ

### Constants

- `C64KIT_RASTER_CYCLES_PER_LINE` - 63 (PAL) or 65 (NTSC if `C64KIT_NTSC` defined)
- `C64KIT_RASTER_LINES` - 312 (PAL) or 263 (NTSC)

### Types

- `typedef void (*raster_frame_fn_t)(void)`
- `typedef void (*raster_line_fn_t)(uint16_t line)`

### Functions

| Function | Description |
|----------|-------------|
| `void raster_init(uint16_t line, raster_frame_fn_t fn)` | Start double-IRQ raster timing |
| `void raster_shutdown(void)` | Stop raster IRQ, restore previous ISR |
| `void raster_set_target_line(uint16_t line)` | Change target raster line |
| `uint16_t raster_get_target_line(void)` | Get configured target line |
| `uint8_t raster_consume_frame_flag(void)` | Returns 1 once per frame, clears latch |
| `uint16_t raster_get_frame_counter(void)` | Monotonic frame counter |
| `uint16_t raster_get_last_irq_line(void)` | Last observed raster line in ISR |
| `void raster_set_line_callback(raster_line_fn_t fn)` | Register per-line callback |

---

## game/stack_guard.h - Stack Overflow Detection

### Constants

- `STACK_GUARD_CANARY_VALUE` - 0xA5

### Functions

| Function | Description |
|----------|-------------|
| `void stack_guard_init(void)` | Write canary to bottom of stack ($0100) |
| `bool stack_guard_check(void)` | Returns true if canary is intact |

---

## sprites/sprite.h - Hardware Sprites

### Constants

- `C64KIT_MAX_HARDWARE_SPRITES` - 8
- `C64KIT_SPRITE_BYTES` - 64 (data size per sprite)
- `C64KIT_SPRITE_ALIGNED` - `__attribute__((aligned(64)))` (use on sprite data arrays)

### Types

**sprite_config_t**:
```c
typedef struct {
    uint8_t index;            // 0-7
    uint16_t data_address;    // Must be 64-byte aligned
    uint16_t screen_address;  // For pointer calculation
    uint16_t x;               // 0-511 (9-bit)
    uint8_t y;                // 0-255
    c64_color_t color;
    bool enabled;
    bool multicolor;
    bool expand_x, expand_y;
    bool behind_background;
} sprite_config_t;
```

**sprite_collision_fn_t**: `void (*)(uint8_t sprite_mask, uint8_t bg_mask)`

### Functions

| Function | Description |
|----------|-------------|
| `bool sprite_apply_config(const sprite_config_t *config)` | Apply full config to hardware sprite |
| `bool sprite_set_data_address(uint8_t index, uint16_t data_addr, uint16_t screen_addr)` | Set sprite data pointer |
| `void sprite_enable(uint8_t index, bool enabled)` | Enable/disable sprite |
| `void sprite_set_position(uint8_t index, uint16_t x, uint8_t y)` | Set sprite position |
| `void sprite_set_color(uint8_t index, c64_color_t color)` | Set sprite color |
| `void sprite_set_multicolor(uint8_t index, bool enabled)` | Enable multicolor mode |
| `void sprite_set_expand_x(uint8_t index, bool enabled)` | Double sprite width |
| `void sprite_set_expand_y(uint8_t index, bool enabled)` | Double sprite height |
| `void sprite_set_priority_behind_bg(uint8_t index, bool behind)` | Set sprite/background priority |
| `void sprite_set_multicolor_shared(c64_color_t c0, c64_color_t c1)` | Set shared multicolor colors |
| `uint8_t sprite_get_collision_mask(void)` | Sprite-sprite collision bitmask |
| `uint8_t sprite_get_bg_collision_mask(void)` | Sprite-background collision bitmask |
| `void sprite_set_collision_callback(sprite_collision_fn_t cb)` | Register collision handler |
| `void sprite_poll_collisions(sprite_collision_fn_t cb)` | Check and call back on collisions |
| `void sprite_update_collisions(void)` | Update internal collision state |

---

## sprites/multiplexer.h - Software Sprite Multiplexer

### Constants

- `C64KIT_MULTIPLEXER_MAX_VIRTUAL` - 24

### Types

**multiplexer_config_t**:
```c
typedef struct {
    uint8_t max_virtual_sprites;     // Up to 24
    uint8_t first_hardware_sprite;   // First HW sprite index to use
    uint8_t hardware_sprite_count;   // Number of HW sprites available
    uint16_t screen_address;
} multiplexer_config_t;
```

**virtual_sprite_t**:
```c
typedef struct {
    uint16_t x;
    uint8_t y;
    uint16_t data_address;
    c64_color_t color;
    bool multicolor;
    bool expand_x, expand_y;
    bool behind_background;
} virtual_sprite_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void multiplexer_init(const multiplexer_config_t *config)` | Initialize multiplexer |
| `void multiplexer_clear(void)` | Clear virtual sprite list for this frame |
| `bool multiplexer_add(const virtual_sprite_t *sprite)` | Add a virtual sprite |
| `void multiplexer_sort_by_y(void)` | Sort sprites by Y for efficient display |
| `void multiplexer_begin_frame(void)` | Prepare for frame display |
| `void multiplexer_apply(void)` | Apply virtual sprites to hardware |
| `uint8_t multiplexer_count(void)` | Number of active virtual sprites |

---

## sprites/animation.h - Sprite Animation

### Types

**sprite_anim_mode_t**:
- `SPRITE_ANIM_ONCE` (0) - Play once, stop on last frame
- `SPRITE_ANIM_LOOP` (1) - Loop back to first frame
- `SPRITE_ANIM_PING_PONG` (2) - Reverse direction at ends

**sprite_animation_t**:
```c
typedef struct {
    const uint16_t *frames;       // Array of data addresses
    uint8_t frame_count;
    uint8_t ticks_per_frame;
    sprite_anim_mode_t mode;
    // Internal state:
    uint8_t current_frame;
    uint8_t tick;
    int8_t direction;
    bool finished;
} sprite_animation_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void sprite_anim_init(sprite_animation_t *anim, const uint16_t *frames, uint8_t count, uint8_t ticks, sprite_anim_mode_t mode)` | Initialize animation |
| `uint16_t sprite_anim_tick(sprite_animation_t *anim)` | Advance animation, returns current data address |
| `uint16_t sprite_anim_current_frame(const sprite_animation_t *anim)` | Current frame data address (no advance) |
| `void sprite_anim_reset(sprite_animation_t *anim)` | Reset to first frame |

---

## music/voice.h - SID Voice Abstraction

### Types

**sid_voice_t**:
```c
typedef struct {
    sid_waveform_t waveform;
    sid_attack_t attack;
    sid_decay_t decay;
    uint8_t sustain;       // 0-15
    sid_release_t release;
    uint16_t frequency;
    uint16_t pulse_width;
} sid_voice_t;
```

**sid_filter_mode_t**:
- `SID_FILTER_MODE_LOW_PASS` (0x10)
- `SID_FILTER_MODE_BAND_PASS` (0x20)
- `SID_FILTER_MODE_HIGH_PASS` (0x40)

**sid_filter_t**:
```c
typedef struct {
    uint16_t cutoff;          // Linear 0-2047. Encoding for SID's split
                              // register ($D415/$D416) is handled internally.
    uint8_t resonance;        // 0-15
    sid_filter_mode_t mode;
    bool route_voice1;
    bool route_voice2;
    bool route_voice3;
} sid_filter_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void sid_voice_play(uint8_t voice, const sid_voice_t *config)` | Play voice with config |
| `void sid_voice_stop(uint8_t voice)` | Stop voice (gate off) |
| `void sid_voice_set_frequency(uint8_t voice, uint16_t freq)` | Change frequency of playing voice |
| `uint16_t sid_voice_note_freq(sid_note_t note)` | Get SID frequency for note |
| `void sid_voice_set_master_volume(uint8_t volume)` | Master volume 0-15 |
| `void sid_filter_apply(const sid_filter_t *filter)` | Apply filter configuration |

---

## music/sfx.h - Sound Effects Engine

### Types

**sfx_step_t**:
```c
typedef struct {
    uint16_t frequency;
    uint16_t pulse_width;
    uint8_t ctrl;              // Waveform | gate bit
    uint8_t ad;                // Attack (hi nybble) | Decay (lo nybble)
    uint8_t sr;                // Sustain (hi nybble) | Release (lo nybble)
    uint8_t duration_frames;   // How many frames this step lasts
} sfx_step_t;
```

**sfx_t**:
```c
typedef struct {
    const sfx_step_t *steps;
    uint8_t step_count;
    uint8_t priority;    // Higher priority preempts lower
    uint8_t voice;       // SID voice to use (0-2)
} sfx_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void sfx_init(void)` | Initialize SFX engine |
| `void sfx_set_default_voice(uint8_t voice)` | Set default voice for effects |
| `bool sfx_trigger(const sfx_t *effect)` | Start playing an effect (returns false if preempted) |
| `void sfx_tick(void)` | Advance SFX state (call once per frame) |
| `bool sfx_is_active(void)` | Check if an effect is currently playing |
| `uint8_t sfx_current_priority(void)` | Priority of active effect |

---

## music/player.h - Music Player

### Types

**music_player_config_t**:
```c
typedef struct {
    uint16_t load_address;
    uint16_t init_address;
    uint16_t play_address;
    uint8_t song_count;
} music_player_config_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `void music_player_init(const music_player_config_t *config)` | Initialize player |
| `bool music_player_start(uint8_t song_index)` | Start playing song |
| `void music_player_tick(void)` | Advance playback (call once per frame) |
| `void music_player_pause(void)` | Pause playback |
| `void music_player_resume(void)` | Resume playback |
| `void music_player_stop(void)` | Stop playback |
| `bool music_player_is_playing(void)` | Check if playing |

---

## mem/layout.h - Memory Layout Constants

### Address Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `C64_PROCESSOR_PORT` | $0001 | CPU banking register |
| `C64_ZP_START` | $0002 | Zero page start |
| `C64_ZP_END` | $00FF | Zero page end |
| `C64_STACK_START` | $0100 | Hardware stack |
| `C64_STACK_END` | $01FF | |
| `C64_DEFAULT_SCREEN` | $0400 | Default screen RAM |
| `C64_SCREEN_SIZE` | 1000 | 40x25 bytes |
| `C64_COLOR_RAM` | $D800 | Color RAM (fixed) |
| `C64_SPRITE_PTR_BASE` | $07F8 | Sprite pointers (default screen) |
| `C64_CHAR_ROM` | $D000 | Character ROM |
| `C64_DEFAULT_CHARSET` | $1000 | Where VIC sees char ROM in bank 0 |
| `C64_VIC_BASE` | $D000 | VIC-II registers |
| `C64_SID_BASE` | $D400 | SID registers |
| `C64_CIA1_BASE` | $DC00 | CIA1 |
| `C64_CIA2_BASE` | $DD00 | CIA2 |
| `C64_BASIC_ROM_START` | $A000 | BASIC ROM |
| `C64_KERNAL_ROM_START` | $E000 | Kernal ROM |
| `C64_VIC_BANK_SIZE` | $4000 | 16KB per VIC bank |
| `C64_VIC_BANK_0..3` | $0000..$C000 | Bank base addresses |

### Macros

| Macro | Description |
|-------|-------------|
| `C64_SPRITE_PTR(addr)` | Convert data address to sprite pointer value (`addr / 64`) |

### Functions

| Function | Description |
|----------|-------------|
| `void mem_bank_out_basic(void)` | Bank out BASIC ROM, reclaim $A000-$BFFF |
| `void mem_bank_out_roms(void)` | Bank out BASIC + Kernal (keep I/O) |
| `void mem_bank_default(void)` | Restore default banking |

---

## mem/zeropage.h - Zero Page Allocation

### Regions

| Region | Range | Description |
|--------|-------|-------------|
| SDK internal | $02-$0F | Reserved for c64kit |
| User | $10-$8F | 128 bytes for your code |
| Kernal | $90-$FF | System use |

### SDK ZP Locations

| Constant | Address | Use |
|----------|---------|-----|
| `C64KIT_ZP_FRAME_COUNT` | $02 | Frame counter low byte |
| `C64KIT_ZP_FRAME_HI` | $03 | Frame counter high byte |
| `C64KIT_ZP_TEMP0` | $04-$05 | Temp pointer 0 |
| `C64KIT_ZP_TEMP1` | $06-$07 | Temp pointer 1 |
| `C64KIT_ZP_IRQ_FLAG` | $08 | Frame-ready flag |

### Macros

```c
ZP_VAR(type, name, addr)   // Declare ZP variable
ZP_PTR(name, addr)         // Declare 16-bit ZP pointer (2 bytes)
```

Example:
```c
ZP_VAR(uint8_t, score, 0x10);     // *score = 42;
ZP_PTR(map_ptr, 0x12);            // *map_ptr = 0x4000;
```

---

## mem/banking.h - Bank Switching

### Types

**banking_cart_mode_t**: `BANKING_CART_8K` (0), `BANKING_CART_16K` (1)

### Functions

| Function | Description |
|----------|-------------|
| `void banking_set_cartridge_mode(banking_cart_mode_t mode)` | Set cartridge mode |
| `banking_cart_mode_t banking_get_cartridge_mode(void)` | Get current mode |
| `void banking_set_cartridge_bank(uint8_t bank)` | Switch cartridge bank |
| `uint8_t banking_get_cartridge_bank(void)` | Get current bank |
| `void banking_set_reu_bank(uint16_t bank)` | Set REU bank |
| `uint16_t banking_get_reu_bank(void)` | Get REU bank |

---

## mem/reu.h - RAM Expansion Unit

### Functions

| Function | Description |
|----------|-------------|
| `bool reu_detect(void)` | Check if REU hardware is present |
| `void reu_init(void)` | Initialize REU |
| `bool reu_transfer_to_reu(uint16_t c64_addr, uint32_t reu_addr, uint16_t length)` | Copy C64 RAM to REU |
| `bool reu_transfer_from_reu(uint16_t c64_addr, uint32_t reu_addr, uint16_t length)` | Copy REU to C64 RAM |

---

## math/fixed.h - Fixed-Point Math

### 8.8 Format (fixed8_t = int16_t)

| Function/Constant | Description |
|--------------------|-------------|
| `FIXED8_ONE` | 256 (1.0 in 8.8) |
| `FIXED8_HALF` | 128 (0.5 in 8.8) |
| `fixed8_t fixed8_from_int(int8_t val)` | Integer to 8.8 |
| `int8_t fixed8_to_int(fixed8_t val)` | 8.8 to integer (truncates) |
| `fixed8_t fixed8_mul(fixed8_t a, fixed8_t b)` | Multiply |
| `fixed8_t fixed8_div(fixed8_t a, fixed8_t b)` | Divide |

### 16.16 Format (fixed16_t = int32_t)

| Function/Constant | Description |
|--------------------|-------------|
| `FIXED16_ONE` | 65536 (1.0 in 16.16) |
| `FIXED16_HALF` | 32768 (0.5 in 16.16) |
| `fixed16_t fixed16_from_int(int16_t val)` | Integer to 16.16 |
| `int16_t fixed16_to_int(fixed16_t val)` | 16.16 to integer |

---

## math/random.h - Random Number Generation

### Functions

| Function | Description |
|----------|-------------|
| `void rng_seed(uint16_t seed)` | Seed the LFSR RNG (0 uses default 0xACE1) |
| `uint8_t rng_next8(void)` | Get random 8-bit value (Galois LFSR) |
| `uint16_t rng_next16(void)` | Get random 16-bit value |
| `void rng_sid_init(void)` | Init SID voice 3 as hardware noise source |
| `uint8_t rng_sid_noise(void)` | Read SID noise register (hardware RNG) |
