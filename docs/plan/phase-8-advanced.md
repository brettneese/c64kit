# Phase 8: Advanced Features

**Goal**: Support for larger, more complex games and improved developer experience.

## Features

### 1. Bank switching
- Support for games >40KB via bank switching
- Cartridge-based banking (8KB/16KB banks)
- REU-based banking (Ultimate 64 built-in REU, up to 16MB)
- SDK API for bank selection and data transfer
- Linker script support for banked code/data

### 2. Scroll engine
- `sdk/include/c64kit/gfx/scroll.h`
- Hardware smooth scrolling (XSCROLL/YSCROLL registers)
- Screen buffer management for scrolling regions
- Horizontal and vertical scrolling
- Color RAM scrolling (separate from screen RAM)
- Parallax scrolling support

### 3. Tile map engine
- `sdk/include/c64kit/gfx/tilemap.h`
- Tiled (.tmx) import via asset pipeline
- Efficient tile rendering with scroll integration
- Multiple layers support
- Collision map generation from tile properties

### 4. Asset pipeline: Tiled maps
- `toolchain/src/assets/tilemap.ts`
- Import .tmx files from Tiled editor
- Convert to screen RAM + color RAM data
- Validate charset references
- Generate collision maps
- Size limit validation

### 5. REU support
- `sdk/include/c64kit/mem/reu.h`
- REU detection and initialization
- DMA transfer API (REU <-> main RAM)
- Transparent paging for large datasets
- Music/graphics streaming from REU

### 6. TypeScript DSL frontend
- Higher-level game description language
- Generates C code that compiles via llvm-mos
- Example:
  ```typescript
  const player = sprite({
      image: "player.png",
      position: { x: 160, y: 100 },
      multicolor: true,
      animations: {
          walk: spritesheet("player-walk.png", { frames: 4, fps: 8 }),
          jump: spritesheet("player-jump.png", { frames: 2, fps: 4 }),
      }
  });
  ```
- Validates constraints at compile time
- Manages memory layout automatically

### 7. LLM error explanations
- Translate compiler errors into fix suggestions
- Map common error patterns to SDK documentation
- Suggest code fixes for type errors, linker errors
- Integrate with MCP server's `c64kit_docs` tool

### 8. Cartridge output
- Beyond .prg, support .crt cartridge images
- 8KB and 16KB cartridge types
- Instant boot (no LOAD/RUN)
- Cartridge header generation

## Deliverables
- Bank switching for larger games
- Hardware smooth scrolling engine
- Tiled map integration
- REU support for massive data
- Optional TypeScript DSL
- Improved LLM error handling
- Cartridge image output

## Key Files Created
```
sdk/include/c64kit/
  gfx/scroll.h
  gfx/tilemap.h
  mem/reu.h
  mem/banking.h
toolchain/src/
  assets/tilemap.ts
  dsl/              # TypeScript DSL compiler
  errors/           # Error explanation engine
```
