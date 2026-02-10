# Getting Started with c64kit

## Prerequisites

1. **llvm-mos** - C compiler targeting MOS 6502/C64. Install to `tools/llvm-mos/` (not committed to git, ~160MB).
   - Download v22.7.0 from https://github.com/llvm-mos/llvm-mos-sdk/releases
   - Extract so `tools/llvm-mos/bin/mos-c64-clang` exists
2. **VICE** - C64 emulator for testing.
   - macOS: `brew install vice` (provides `x64sc`)
3. **Bun** - JavaScript runtime for the toolchain CLI.
   - Install: https://bun.sh

## Project Structure

A c64kit project is a directory with at minimum:

```
my_game/
  src/main.c        # Your game code
  memory.toml       # Optional: memory layout configuration
```

### memory.toml (optional)

Defines memory regions and VIC bank for the build system:

```toml
[system]
region = "pal"

[memory]

[memory.code]
start = 0x0820
end = 0x3FFF

[memory.screen]
start = 0x0400
end = 0x07E7

[vic]
bank = 0
```

If omitted, defaults to VIC bank 0 with screen at $0400.

## Build & Run

```bash
# Build only (produces build/game.prg)
bun run toolchain/src/cli.ts build my_game

# Build and launch in VICE
bun run toolchain/src/cli.ts run my_game

# Build an included example
bun run toolchain/src/cli.ts build examples/hello_world
bun run toolchain/src/cli.ts run examples/hello_world
```

## Hello World Walkthrough

```c
#include <c64kit/c64kit.h>

int main(void) {
    // Set border and background to blue
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);

    // Clear screen: fill with space (code 32), light blue text
    text_clear_screen(32, C64_LIGHT_BLUE);

    // Write text at column 10, row 5
    text_put_string(10, 5, "HELLO WORLD", C64_WHITE);

    // C64 programs don't exit -- loop forever
    for (;;) {}
    return 0;
}
```

Key points:
- `#include <c64kit/c64kit.h>` pulls in the entire SDK
- All hardware access through typed functions: `vic_set_border_color()`, not `*(uint8_t*)0xD020 = 6`
- Colors use the `c64_color_t` enum: `C64_BLUE`, `C64_WHITE`, etc.
- Screen is 40 columns x 25 rows. `text_put_string(x, y, str, color)`.
- The program must loop forever (no OS to return to)

## Game Loop Walkthrough

For anything interactive, use the game loop framework. This example from `examples/bouncing_ball` bounces a character around the screen with joystick control:

```c
#include <c64kit/c64kit.h>

static uint8_t ball_x = 20, ball_y = 12;
static int8_t vel_x = 1, vel_y = 1;

// Called once at startup
static void game_init(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);
    text_put_string(10, 1, "BOUNCING BALL", C64_WHITE);
}

// Called once per frame -- do game logic
static void game_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);

    if (joy.left)  vel_x = -1;
    if (joy.right) vel_x = 1;
    if (joy.up)    vel_y = -1;
    if (joy.down)  vel_y = 1;

    int16_t nx = (int16_t)ball_x + vel_x;
    int16_t ny = (int16_t)ball_y + vel_y;

    if (nx < 0 || nx > 39) { vel_x = -vel_x; nx = ball_x; }
    if (ny < 2 || ny > 24) { vel_y = -vel_y; ny = ball_y; }

    ball_x = (uint8_t)nx;
    ball_y = (uint8_t)ny;
}

// Called once per frame after update -- do drawing
static void game_render(void) {
    text_clear_screen(32, C64_LIGHT_BLUE);          // Simple approach
    text_put_char(ball_x, ball_y, 'O', C64_WHITE);
}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,             // Trigger after visible area
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };
    game_run(&config, game_init, game_update, game_render);
    return 0;
}
```

The game loop:
1. Waits for the raster IRQ (frame sync)
2. Polls input automatically
3. Calls `update(frame_counter)` for logic
4. Calls `render()` for drawing

## Where to Go Next

- **[API Reference](api-reference.md)** - Complete function/type reference for all modules
- **[Cookbook](cookbook.md)** - Task-oriented "how to..." recipes
- **[Examples](examples.md)** - Annotated walkthrough of all 5 included examples
- **[Hardware Guide](hardware-guide.md)** - C64 hardware constraints and common mistakes
- **[c64kit.md](c64kit.md)** - Single-file comprehensive reference (great for LLM context)
