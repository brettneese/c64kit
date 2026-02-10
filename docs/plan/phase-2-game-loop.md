# Phase 2: Game Loop + Input

**Goal**: Bouncing ball demo runs at stable 50fps PAL. Game loop framework usable for all subsequent phases.

## Steps

### 1. Stable raster IRQ
- `sdk/src/raster.c` implementing double-IRQ technique
- Inline asm only for the entry/exit trampoline (`pha`/`txa`/`tya`/`pla`) and NOP-slide
- All other logic in C
- PAL timing by default (63 cycles/line, raster line 251)
- NTSC support via `#define C64KIT_NTSC`

### 2. Game loop framework
- `sdk/include/c64kit/game/loop.h` + `sdk/src/game_loop.c`
- `game_run()` function taking config struct + init/update/render callbacks:
  ```c
  game_config_t config = {
      .video_mode = VIDEO_MODE_TEXT,
      .raster_line = 251,
      .frame_rate = FRAME_RATE_PAL_50HZ,
      .sprite_count = 0,
      .use_sound = false,
  };
  game_run(&config, game_init, game_update, game_render);
  ```
- Handles: IRQ setup, frame timing, BASIC ROM bank-out, music player tick
- `game_update()` receives frame counter as argument

### 3. Input scanning
- `sdk/include/c64kit/game/input.h` + `sdk/src/input.c`
- Typed `joy_state_t` struct with `up`, `down`, `left`, `right`, `fire` booleans
- Reads CIA1 port A/B correctly
- `input_get_joy(JOY_PORT1)` / `input_get_joy(JOY_PORT2)`
- Keyboard scanning utilities

### 4. Stack guard
- `sdk/src/stack_guard.c`
- Writes canary at `$0100`
- Checks canary in frame loop
- Debug builds: flashes border red on overflow

### 5. Bouncing ball example
- `examples/bouncing_ball/src/main.c`
- Uses game loop, joystick input
- Character-mode "ball" that bounces around screen
- Demonstrates init/update/render separation

### 6. VICE headless tests
- Assert frame counter increments correctly
- Assert input state after simulated keypress (via VICE `-keybuf`)
- Assert IRQ fires on correct raster line (read raster register)

## Deliverables
- Stable 50fps PAL game loop
- Joystick + keyboard input via typed API
- Bouncing ball demo
- Stack overflow detection in debug builds

## Key Files Created
```
sdk/
  include/c64kit/game/loop.h
  include/c64kit/game/input.h
  src/game_loop.c
  src/raster.c
  src/input.c
  src/stack_guard.c
examples/
  bouncing_ball/
    src/main.c
    memory.toml
```
