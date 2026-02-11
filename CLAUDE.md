# c64kit - LLM-Friendly C64 Game Development Toolchain

## Project Overview
c64kit is a cross-compiler toolchain for Commodore 64 game development, designed so LLMs can produce working C64 games. It wraps the llvm-mos C compiler with a typed SDK that eliminates common footguns.

## Architecture
- **SDK** (`sdk/`): C headers + source files compiled by llvm-mos. Typed wrappers over VIC-II, SID, CIA registers.
- **Toolchain** (`toolchain/`): Bun/TypeScript CLI for build, run, test, asset pipeline, static analysis.
- **MCP Server** (`mcp/`): Model Context Protocol server for LLM integration.
- **Examples** (`examples/`): Working example projects.

## Build Commands
```bash
bun run toolchain/src/cli.ts build              # Build current project
bun run toolchain/src/cli.ts build examples/hello_world  # Build example
bun run toolchain/src/cli.ts run examples/hello_world    # Build + run in VICE
```

## Key Technical Details

### llvm-mos (Compiler)
- Installed at `tools/llvm-mos/` (not committed, ~160MB)
- C64 compiler: `tools/llvm-mos/bin/mos-c64-clang`
- SDK headers at: `tools/llvm-mos/mos-platform/c64/include/`
- Provides `VIC`, `SID`, `CIA1`, `CIA2` register struct access from `<c64.h>`
- Pinned to v22.7.0

### SDK Design Principles
- Every hardware register access goes through a typed `static inline` function
- No magic numbers in user code -- named enums for all constants
- `_Static_assert` for compile-time constraint validation where possible
- SDK wraps llvm-mos's raw structs (`struct __vic2`, `struct __sid`, `struct __6526`)

### C64 Hardware Constraints (common LLM mistakes to avoid)
- VIC-II: screen, charset, sprites must all be in the same 16KB bank
- Sprite pointers = data_address / 64, stored at end of screen RAM ($07F8-$07FF)
- Sprite data must be 64-byte aligned
- SID frequency is a 16-bit value, not Hz -- use the lookup table
- Color RAM is always at $D800 regardless of VIC bank
- Raster IRQ: line 0 is top of screen, line 251 is after visible area (PAL)
- BASIC ROM at $A000-$BFFF is unmapped to reclaim 8KB
- CIA1 port A is shared between joystick port 2 and keyboard rows -- combining `input_get_joy()` + `input_key_pressed()` causes ghosting. Use `input_get_joy_or_keys()` for games that accept both
- SID filter cutoff is 0-2047 (11 bits). The SDK encodes it into the split register layout ($D415/$D416) automatically

### VICE Emulator
- Installed at `/opt/homebrew/bin/x64sc` (version 3.10)
- Launch: `x64sc -autostartprgmode 1 game.prg`
- Headless: `x64sc -warp -limitcycles N -exitscreenshot screenshot.png game.prg`

## File Conventions
- SDK headers: `sdk/include/c64kit/*.h` -- `static inline` functions, no .c files needed for most
- SDK source: `sdk/src/*.c` -- only for non-trivial implementations
- Toolchain: TypeScript, Bun runtime
- Examples: each in `examples/<name>/` with `src/main.c` and optional `memory.toml`
