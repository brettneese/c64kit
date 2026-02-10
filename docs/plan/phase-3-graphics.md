# Phase 3: Graphics + Asset Pipeline

**Goal**: Sprite-based game demo with custom charset and animations.

## Steps

### 1. Sprite API
- `sdk/include/c64kit/sprites/sprite.h` + `sdk/src/sprite.c`
- Config structs with automatic 64-byte alignment enforcement
- Enable/disable, position, color, expand, priority via typed API
- Multicolor and hi-res sprite support
- Hardware collision detection wrapped with callbacks
- Sprite pointer management (address / 64, VIC bank aware)

### 2. Sprite multiplexer
- `sdk/include/c64kit/sprites/multiplexer.h` + `sdk/src/multiplexer.c`
- Y-sort based multiplexer for >8 virtual sprites
- Raster IRQ driven, re-uses hardware sprites across screen
- Configurable max virtual sprites (up to ~24 practical limit)
- Automatic sorting and scheduling

### 3. Sprite animation
- `sdk/include/c64kit/sprites/animation.h`
- Frame arrays from asset pipeline
- Configurable frame rate, loop modes (once, loop, ping-pong)
- Per-frame tick integrated into game loop

### 4. Charset API
- `sdk/include/c64kit/gfx/charset.h` + `sdk/src/charset.c`
- Custom character loading from binary data
- Character ROM copy to RAM (handles I/O bank switching correctly)
- Screen writing utilities with color support

### 5. Text system
- `sdk/include/c64kit/gfx/text.h` + `sdk/src/text.c`
- `text_put_char()`, `text_put_string()`, `text_clear_screen()`
- Positioned text output with color
- Number-to-string conversion (no printf dependency)

### 6. Asset pipeline: sprites
- `toolchain/src/assets/sprite.ts`
- PNG (24x21 or 12x21 multicolor) -> sprite binary + C header
- Auto-quantize to C64 palette (nearest color matching)
- Validate size constraints
- 64-byte aligned output
- Spritesheet splitting with animation struct generation

### 7. Asset pipeline: charset
- `toolchain/src/assets/charset.ts`
- PNG (8x8 tiles) -> custom charset binary
- Map to screen codes
- Validate 256 character limit
- Generate C header with screen code constants

### 8. Asset pipeline: bitmap
- `toolchain/src/assets/bitmap.ts`
- PNG (320x200 hires / 160x200 multicolor) -> bitmap + screen + color data
- **Color clash detection**: analyze each 4x8 cell (multicolor) or 8x8 cell (hires)
- Visual error map showing cells that exceed color limits
- Fail build on clash (with override flag)

### 9. Bitmap mode support
- `sdk/include/c64kit/gfx/bitmap.h` + `sdk/src/bitmap.c`
- Hires (320x200, 2 colors per 8x8 cell) and multicolor (160x200, 4 colors per 4x8 cell)
- VIC-II mode configuration
- Bitmap data loading from asset pipeline output

### 10. Memory budget tracker
- `toolchain/src/analysis/memory.ts`
- Post-build linker map analysis
- ASCII/HTML visualization of 64KB address space
- Per-region usage reporting (code, screen, charset, sprites, music, free)
- Warn when approaching limits

## Deliverables
- Sprite-based game demo with custom charset
- Sprite animations from spritesheet
- Asset pipeline for sprites, charset, bitmaps
- Color clash detection for bitmap modes
- Memory budget visualization

## Key Files Created
```
sdk/
  include/c64kit/sprites/sprite.h
  include/c64kit/sprites/multiplexer.h
  include/c64kit/sprites/animation.h
  include/c64kit/gfx/charset.h
  include/c64kit/gfx/text.h
  include/c64kit/gfx/bitmap.h
  src/sprite.c
  src/multiplexer.c
  src/charset.c
  src/text.c
  src/bitmap.c
toolchain/src/assets/
  sprite.ts
  charset.ts
  bitmap.ts
toolchain/src/analysis/
  memory.ts
```
