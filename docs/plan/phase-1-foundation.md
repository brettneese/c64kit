# Phase 1: Foundation (SDK + Build Chain)

**Goal**: `c64kit build && c64kit run` produces a working .prg from C + SDK. VICE screenshot test passes.

## Steps

### 1. Install llvm-mos toolchain
- Prebuilt binary via GitHub release (macOS arm64): `llvm-mos-macos.tar.xz`
- Pin to release tag v22.7.0
- Install to `/usr/local/llvm-mos` or project-local `tools/` directory
- Remove quarantine: `xattr -d com.apple.quarantine llvm-mos-macos.tar.xz`
- Verify `mos-c64-clang --version` works
- Docker fallback for CI (see `docker/Dockerfile`)

### 2. Create `sdk/CMakeLists.txt`
- llvm-mos CMake build for SDK as a static library
- Target: `mos-c64-clang` with `-Os` for release, `-Og -g` for debug
- Build outputs: `libc64kit.a` + installed headers
- Use llvm-mos-sdk's CMake toolchain file

### 3. Create hardware register headers
Files:
- `sdk/include/c64kit/hw/vic.h` -- VIC-II typed wrappers (border, background, screen control, sprite control, raster, memory control)
- `sdk/include/c64kit/hw/sid.h` -- SID typed wrappers (voice config, filter, volume)
- `sdk/include/c64kit/hw/cia.h` -- CIA1/CIA2 typed wrappers (timers, I/O ports, interrupts)
- `sdk/include/c64kit/hw/colors.h` -- Named color constants (COLOR_BLACK through COLOR_LIGHT_GRAY)

Approach:
- `static inline` functions over `volatile uint8_t*` register access
- Named `enum` constants for every VIC-II mode, SID parameter, color value, CIA config
- No magic numbers in user code

### 4. Create `memory.toml` schema + linker script generator
- `toolchain/src/linker/generator.ts`: reads `memory.toml`, writes `link.ld`
- Schema defines named regions: code, screen, charset, sprites, music, bss, data
- Validates no overlaps between regions
- Validates VIC bank constraints (screen + charset + sprites must be in same 16KB bank)
- Default `memory.toml` template in project root

### 5. Create `c64kit` CLI
- `toolchain/src/cli.ts` (Bun entry point)
- Commands:
  - `c64kit init` -- scaffold project (src/main.c, memory.toml, Makefile)
  - `c64kit build` -- asset pipeline -> linker script gen -> llvm-mos compile -> .prg
  - `c64kit run` -- build + launch VICE with `x64sc -autostartprgmode 1`
- Build pipeline:
  1. Parse `memory.toml`
  2. Generate `build/link.ld`
  3. Compile all `.c` files in `src/` with `mos-c64-clang`
  4. Link with SDK library and generated linker script
  5. Output `build/game.prg`

### 6. Create hello world example
- `examples/hello_world/src/main.c`:
  - Uses SDK to clear screen
  - Sets border/background color via `vic_set_border_color()` / `vic_set_bg_color()`
  - Writes "HELLO WORLD" to screen RAM via `text_put_string()`
  - No raw address writes
- `examples/hello_world/memory.toml`: default layout

### 7. VICE headless smoke test
- `test/e2e/hello_world.test.ts` (Bun test)
- Builds the example
- Runs in VICE with `-warp -limitcycles 5000000 -exitscreenshot build/screenshot.png`
- Asserts screenshot matches baseline in `test/baselines/`

## Deliverables
- Working `c64kit build && c64kit run` pipeline
- Hello world .prg that runs in VICE
- VICE screenshot test passes
- SDK headers provide typed access to VIC-II, SID, CIA registers

## Key Files Created
```
sdk/
  include/c64kit/
    hw/vic.h
    hw/sid.h
    hw/cia.h
    hw/colors.h
    c64kit.h
  CMakeLists.txt
toolchain/
  src/cli.ts
  src/linker/generator.ts
  package.json
  tsconfig.json
examples/
  hello_world/
    src/main.c
    memory.toml
memory.toml              # Default template
```
