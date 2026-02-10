# c64kit

LLM-friendly Commodore 64 game development toolchain.

c64kit wraps the [llvm-mos](https://llvm-mos.org) C compiler with a typed SDK that eliminates common C64 development footguns. No magic numbers, no raw POKEs -- everything through named enums and typed functions.

## Quick Start

```bash
# Install llvm-mos toolchain (~160MB)
make setup

# Build and run the hello world example
bun run toolchain/src/cli.ts build examples/hello_world
bun run toolchain/src/cli.ts run examples/hello_world
```

## Prerequisites

- [Bun](https://bun.sh) (v1.3+)
- [VICE](https://vice-emu.sourceforge.io/) (`brew install vice`)
- llvm-mos SDK (installed via `make setup`)

## What It Looks Like

```c
#include <c64kit/c64kit.h>

int main(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);
    text_put_string(10, 12, "HELLO WORLD", C64_WHITE);
    for (;;) {}
}
```

No `*(volatile uint8_t*)0xD020 = 6`. No `POKE 53280, 6`. Just `vic_set_border_color(C64_BLUE)`.

## Project Structure

```
sdk/           C headers + source for the c64kit SDK
toolchain/     Bun/TypeScript CLI (build, run, test)
mcp/           MCP server for LLM integration (planned)
examples/      Working examples
docs/          Documentation (API reference, cookbook, examples, hardware guide)
```

## SDK Modules

| Module | Header | Description |
|--------|--------|-------------|
| VIC-II | `hw/vic.h` | Display control, colors, raster, bank config |
| SID | `hw/sid.h` | Sound voices, ADSR, note frequencies |
| CIA | `hw/cia.h` | Joystick, keyboard, timers |
| Colors | `hw/colors.h` | All 16 C64 colors as named enum |
| Text | `gfx/text.h` | Screen text output, clear, numbers |
| Sprite | `sprites/sprite.h` | Sprite config, positioning, collision polling |
| Music | `music/voice.h` | SID voice control, SFX engine, music player wrapper |
| Memory | `mem/layout.h` | Named addresses, ROM banking |
| Zero Page | `mem/zeropage.h` | ZP variable allocation |
| Fixed Point | `math/fixed.h` | 8.8 and 16.16 fixed-point math |
| Random | `math/random.h` | LFSR RNG + SID noise |

## Documentation

See [docs/](docs/) for full documentation:
- **[c64kit.md](docs/c64kit.md)** - Single-file comprehensive reference (ideal for LLM context)
- **[Getting Started](docs/getting-started.md)** - Project setup, hello world, build/run
- **[API Reference](docs/api-reference.md)** - Complete API reference for all modules
- **[Cookbook](docs/cookbook.md)** - Task-oriented recipes
- **[Examples](docs/examples.md)** - Annotated walkthrough of all examples
- **[Hardware Guide](docs/hardware-guide.md)** - C64 hardware constraints and common mistakes
