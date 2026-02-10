# c64kit: LLM-Friendly Commodore 64 Game Development Toolchain

## Context

LLMs are terrible at writing 6502 assembly. They hallucinate opcodes, miscount cycles, trash registers, and have no intuition for the C64's memory-mapped I/O. Raw C via cc65 isn't much better -- pointer arithmetic, magic numbers for hardware registers, manual memory layout, and zero-page conflicts are all landmines.

**c64kit** is a cross-compiler toolchain designed from the ground up so that LLMs can produce working, graphics-and-sound-heavy C64 minigames. The core idea: encode C64 hardware constraints into a type system, wrap every footgun in a safe abstraction, and provide introspection/testing/debugging tools that let the LLM verify its own work.

### Related Projects

- **c64bridge** -- MCP server that controls real C64 hardware (Ultimate 64) and VICE emulator
- **vibe64** -- Demo system with TypeScript host + KickAssembler C64 renderer

c64kit complements these: c64bridge handles the "last mile" (hardware deployment, state inspection), while c64kit handles development (writing, compiling, testing, debugging).

## Architecture

```
 LLM (Claude)
    |
    | MCP Protocol
    v
 c64kit MCP Server (Bun/TS)
    |
    +-- Project Manager (scaffold, build, run, test, watch)
    +-- Introspection Engine ("what sprites are free?", "show memory map")
    +-- Asset Pipeline (PNG->sprites, WAV->SID, Tiled->screen data)
    +-- Static Analyzer (memory budget, ZP conflicts, raster time, VIC bank checks)
    +-- Test Runner (VICE headless, screenshot regression, register assertions)
    +-- Live Debugger (VICE binary monitor, hot reload, raster profiler)
    +-- c64bridge Client (Phase 7+: hardware deployment + verification)
    |
    v
 llvm-mos Compiler (C -> optimized 6502)
    |
    v
 c64kit SDK (C headers + runtime library)
    |  - Typed hardware register access (VIC-II, SID, CIA)
    |  - Game loop framework with stable raster IRQ
    |  - Sprite system with automatic multiplexer
    |  - SID voice abstraction + music driver
    |  - Memory manager (linker scripts from config, ZP allocator)
    |  - Fixed-point math, lookup tables, fast RNG
    v
 .prg / .crt output -> VICE or real C64 hardware
```

## Key Technical Decisions

### llvm-mos over cc65
- 10-20% better code generation (critical on 1MHz CPU)
- LTO means SDK inline functions have zero overhead
- clang diagnostics produce far more actionable error messages for LLMs
- C++ freestanding available if we want `constexpr` later
- Tradeoff: younger project, smaller community. Mitigated by pinning releases.

### C with rich SDK as source language
- LLMs generate C far more reliably than Rust (borrow checker is an LLM failure mode)
- C maps directly to 6502 behavior (`uint8_t` = byte, `uint16_t` = two bytes)
- SDK compensates for C's footguns with typed APIs, bounds checking, static analysis
- TypeScript DSL frontend generating C could be added later (Phase 8+)

### Bun over Node.js
- 2-3x faster TS execution (matters for asset pipeline and test runner)
- Native test runner
- Consistent with vibe64's choice

### Separate MCP server (not extending c64bridge)
- Different concerns: c64kit = development toolchain, c64bridge = hardware control
- LLM sessions can connect to both simultaneously
- No fork/maintenance burden on c64bridge

## Things You Might Not Have Thought About

1. **Color clash detection** -- Multicolor bitmap mode limits each 4x8 cell to 3 colors + background. The asset pipeline must detect violations and show a visual error map.
2. **PAL vs NTSC timing** -- 63 vs 65 cycles/line, 312 vs 263 lines. SDK defaults to PAL, supports NTSC.
3. **BASIC ROM banking** -- `game_run()` banks out BASIC ROM to reclaim 8KB at $A000-$BFFF.
4. **Character ROM shadowing** -- Char ROM at $D000 overlaps I/O. Copying requires briefly banking with IRQs disabled.
5. **Sprite pointer addressing** -- Pointers are `address / 64` and must be in the VIC bank. Three-way constraint.
6. **Floating point is catastrophic** -- Soft-float on 1MHz 6502 is unusably slow. SDK provides fixed-point math.
7. **Debug vs release builds** -- Debug: stack canary, bounds checks, VICE symbols, raster timing. Release: stripped, `-Os`.
8. **Cartridge output** -- Support 8KB/16KB .crt images beyond .prg.
9. **REU support** -- Ultimate 64 has built-in REU, up to 16MB paging.
10. **Multi-file projects** -- Separate compilation + LTO linking via `src/` convention.

## Repository Structure

```
c64kit/
  sdk/
    include/c64kit/          # All public headers
      hw/                    # vic.h, sid.h, cia.h, colors.h
      mem/                   # layout.h, zeropage.h
      game/                  # loop.h, input.h
      sprites/               # sprite.h, multiplexer.h, animation.h
      music/                 # player.h, sfx.h, voice.h
      gfx/                   # text.h, bitmap.h, scroll.h, charset.h
      math/                  # fixed.h, tables.h, random.h
      c64kit.h               # Master include
    src/                     # Implementation files (.c)
    CMakeLists.txt           # llvm-mos build
  toolchain/
    src/
      cli.ts                 # CLI entry point
      project/               # scaffold, build, config
      assets/                # sprite, charset, bitmap, music converters
      analysis/              # memory budget, raster time, bank check, ZP check
      test/                  # runner, vice_client, screenshot comparison
      debug/                 # hot reload, inspector, profiler
      linker/                # link.ld generator
    package.json
  mcp/
    src/
      server.ts              # MCP entry point
      tools/                 # project, introspect, asset, analyze, debug, docs, template
      resources/             # SDK docs, project state, error catalog
      prompts/               # Session bootstrapping
    package.json
  examples/                  # hello_world, bouncing_ball, space_shooter, music_player
  templates/                 # Game/demo project templates
  test/                      # sdk/ (C fixtures), toolchain/ (Bun tests), e2e/, baselines/
  docker/Dockerfile          # llvm-mos + VICE headless
  CLAUDE.md                  # LLM guidance
  memory.toml                # Default memory layout template
  Makefile                   # Top-level convenience targets
  package.json               # Workspace root
```

## Implementation Phases

- [Phase 1: Foundation](phase-1-foundation.md) -- SDK + build chain
- [Phase 2: Game Loop](phase-2-game-loop.md) -- Game loop + input + stable raster
- [Phase 3: Graphics](phase-3-graphics.md) -- Sprites, charset, asset pipeline, bitmap modes
- [Phase 4: Audio](phase-4-audio.md) -- SID voice API, SFX engine, music player
- [Phase 5: MCP Server](phase-5-mcp.md) -- MCP server, introspection, resources, prompts
- [Phase 6: Testing](phase-6-testing.md) -- VICE binary monitor, test runner, hot reload, profiling
- [Phase 7: Hardware](phase-7-hardware.md) -- c64bridge integration for real hardware
- [Phase 8: Advanced](phase-8-advanced.md) -- Bank switching, scrolling, tile maps, REU, TS DSL

## Verification Strategy

1. **SDK correctness**: Every module has VICE headless tests asserting specific register/memory values
2. **Toolchain correctness**: Bun unit tests for asset pipeline, memory layout, linker script generation
3. **End-to-end**: Build + run + screenshot baseline comparison for all examples
4. **CI pipeline**: llvm-mos + VICE headless in Docker, run full suite on every push
5. **LLM smoke tests**: Automated MCP tool call sequences that create, build, and verify a game
