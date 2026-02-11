# C64 Hardware Guide for c64kit

Critical hardware constraints that are easy to get wrong. c64kit handles many of these internally, but understanding them prevents subtle bugs.

---

## Memory Map

```
$0000-$0001  CPU Port (memory banking control)
$0002-$00FF  Zero Page (fast 8-bit addressing)
$0100-$01FF  Stack (256 bytes, grows downward)
$0200-$03FF  System variables / input buffer
$0400-$07E7  Default Screen RAM (40x25 = 1000 bytes)
$07E8-$07F7  Unused (between screen and sprite pointers)
$07F8-$07FF  Sprite Pointers (8 bytes, one per sprite)
$0800-$9FFF  Free RAM for code + data
$A000-$BFFF  BASIC ROM (can be banked out for 8KB extra RAM)
$C000-$CFFF  Free RAM (4KB)
$D000-$D3FF  VIC-II registers
$D400-$D7FF  SID registers
$D800-$DBFF  Color RAM (1000 nybbles, always here)
$DC00-$DCFF  CIA1 (keyboard, joystick, IRQ timer)
$DD00-$DDFF  CIA2 (serial, VIC bank, NMI timer)
$DE00-$DFFF  I/O expansion area
$E000-$FFFF  Kernal ROM (can be banked out)
```

---

## VIC Bank Rule

**The most common source of bugs**: Screen RAM, character set data, and sprite data must ALL be within the same 16KB VIC bank.

| Bank | Range | CIA2 bits |
|------|-------|-----------|
| VIC_BANK_0 | $0000-$3FFF | 3 (default) |
| VIC_BANK_1 | $4000-$7FFF | 2 |
| VIC_BANK_2 | $8000-$BFFF | 1 |
| VIC_BANK_3 | $C000-$FFFF | 0 |

Example: If screen is at $0400 (bank 0), sprite data and charset must also be in $0000-$3FFF.

c64kit's `vic_configure()` handles the bank switching correctly. When using `sprite_apply_config()`, make sure `data_address` is in the same bank as `screen_address`.

---

## Sprite Data Alignment

Sprite data must be **64-byte aligned**. Each sprite is 24x21 pixels = 63 bytes of data + 1 padding byte = 64 bytes total.

```c
// Correct: use C64KIT_SPRITE_ALIGNED
static uint8_t my_sprite[64] C64KIT_SPRITE_ALIGNED;

// Wrong: no alignment guarantee
static uint8_t my_sprite[64];  // May not be 64-byte aligned!
```

The sprite pointer value stored at `screen + $03F8 + index` is `data_address / 64`. c64kit's `sprite_set_data_address()` and `sprite_apply_config()` compute this automatically.

---

## Sprite Pointer Calculation

For default screen at $0400:
- Sprite pointers are at $07F8-$07FF (one byte per sprite, 8 sprites)
- Pointer value = `data_address / 64`
- If sprite data is at $0800, pointer = $0800/64 = 32

For screen at other addresses: pointers are at `screen_address + $03F8`.

c64kit handles this -- just pass both `data_address` and `screen_address` to the sprite functions.

---

## SID Frequency is NOT Hz

The SID frequency register is a 16-bit value computed as:

```
freq_reg = note_hz * 16777216 / 985248  (PAL)
```

Do NOT write Hz values directly. Always use the lookup table:

```c
// Correct
sid_voice_set_frequency(0, sid_voice_note_freq(NOTE_A4));

// Wrong - this is NOT 440 Hz
sid_voice_set_frequency(0, 440);
```

The `sid_freq_table[]` and `sid_note_freq()` / `sid_voice_note_freq()` functions handle the conversion.

---

## Color RAM is Always at $D800

Color RAM is fixed at $D800 regardless of VIC bank or screen location. When you move the screen to a different address, screen RAM moves but color RAM stays at $D800.

Each byte in color RAM corresponds to a screen position. Only the low nybble matters (4-bit color value, 0-15).

```c
// These are equivalent:
text_put_char(5, 3, 'A', C64_WHITE);
// vs manual (don't do this with c64kit, but for understanding):
// SCREEN_RAM[3*40+5] = screencode;
// COLOR_RAM[3*40+5] = 1;  // White
```

---

## Screen Codes vs ASCII

The C64 screen uses screen codes, NOT ASCII. Key differences:

| Character | ASCII | Screen Code |
|-----------|-------|-------------|
| @ | 64 | 0 |
| A-Z | 65-90 | 1-26 |
| space | 32 | 32 |
| 0-9 | 48-57 | 48-57 |

c64kit's `text_put_string()` and `text_put_char()` convert automatically. Use `text_put_code()` to write raw screen codes (for graphics characters).

---

## Raster Lines

The electron beam draws the screen line by line. The VIC-II generates an interrupt when a specific line is reached.

**PAL** (European): 312 lines total, 63 cycles per line
- Lines 0-50: top border
- Lines 51-250: visible area (200 pixel rows)
- Lines 251-311: bottom border + vertical blank

**NTSC** (US): 263 lines total, 65 cycles per line
- Lines 0-40: top border
- Lines 41-240: visible area
- Lines 241-262: bottom border + vertical blank

**Standard game loop raster line**: 251 (just after visible area on PAL). This gives the most time for game logic before the next frame.

```c
game_config_t config = {
    .raster_line = 251,  // Standard: after visible area
    // ...
};
```

---

## No Floating Point

The 6502 has no FPU. The C compiler will use soft-float emulation which is **catastrophically slow** (~1000x penalty on a 1MHz CPU).

Use fixed-point math instead:

```c
// 8.8 format: 8 bits integer, 8 bits fraction
fixed8_t speed = fixed8_from_int(2);      // 2.0
fixed8_t half = FIXED8_HALF;              // 0.5
fixed8_t result = fixed8_mul(speed, half); // 1.0

// Extract integer part for screen coordinates
uint8_t pixel_x = (uint8_t)fixed8_to_int(player_x);
```

Never use `float` or `double` in c64kit code.

---

## Character ROM Shadowing

Character ROM at $D000 shares address space with VIC-II I/O registers. To read character ROM:

1. Disable interrupts
2. Set processor port to bank in char ROM (bit 2 of $0001)
3. Copy data
4. Restore processor port
5. Re-enable interrupts

c64kit's `charset_copy_rom_to_ram()` handles this correctly. Don't read $D000 directly without banking.

---

## Maximum 8 Hardware Sprites

The VIC-II has exactly 8 hardware sprites (indices 0-7). To display more, use the software multiplexer which reuses hardware sprites across different vertical positions.

```c
// Reserve sprites 1-7 for multiplexer, keep 0 for player
multiplexer_config_t cfg = {
    .max_virtual_sprites = 16,
    .first_hardware_sprite = 1,
    .hardware_sprite_count = 7,
    .screen_address = 0x0400,
};
multiplexer_init(&cfg);
```

The multiplexer can display up to 24 virtual sprites, but sprites on the same raster line are limited to the available hardware sprites.

---

## Banking Out BASIC ROM

The C64 starts with BASIC ROM mapped at $A000-$BFFF. Since c64kit games don't use BASIC, you can reclaim this 8KB:

```c
mem_bank_out_basic();  // Gain 8KB at $A000-$BFFF
```

The llvm-mos linker typically does this automatically. The `mem_bank_out_roms()` function also banks out Kernal ROM ($E000-$FFFF) but keeps I/O mapped.

---

## Zero Page is Precious

Zero page ($00-$FF) is the only memory range with fast direct addressing on the 6502. It's ~2x faster than regular memory access.

c64kit reserves $02-$0F. Your code gets $10-$8F (128 bytes). Don't waste it.

```c
ZP_VAR(uint8_t, player_x, 0x10);
ZP_VAR(uint8_t, player_y, 0x11);
ZP_PTR(level_ptr, 0x12);  // 2 bytes: 0x12-0x13
```

---

## Timing Budget

At 1MHz (PAL: 985,248 cycles/sec), you have approximately 19,705 cycles per frame at 50fps.

| Operation | Approximate Cycles |
|-----------|-------------------|
| Screen clear (1000 bytes) | ~6,000 |
| Draw one character | ~20 |
| Read joystick | ~50 |
| 8-bit multiply | ~100 |
| 16-bit multiply | ~400 |

If your game loop exceeds the frame budget, it will skip frames. Use the frame counter to detect this.

---

## CIA1 Keyboard/Joystick Port Sharing

CIA1 port A ($DC00) is shared between joystick port 2 and the keyboard row select output. When reading the keyboard matrix, port A drives row select lines low. When reading joystick port 2, port A is read as input.

**Problem**: If you read both keyboard and joystick in the same polling cycle (as `input_poll()` does), residual keyboard row drive can ghost through to the joystick reading. For example, pressing 'W' (row 1, col 1) pulls a line low that the joystick port interprets as "down", canceling a simultaneous "up" press.

**Solution**: Use `input_get_joy_or_keys()` which checks mapped keyboard keys first. If any are pressed, it returns keyboard-only state. Otherwise it returns the joystick reading, avoiding the ghosting window entirely.

### C64 Keyboard Matrix Reference

```
         Col 0    Col 1    Col 2    Col 3    Col 4    Col 5    Col 6    Col 7
Row 0:   DEL      RETURN   CRSR-R   F7       F1       F3       F5       CRSR-D
Row 1:   3        W        A        4        Z        S        E        LSHIFT
Row 2:   5        R        D        6        C        F        T        X
Row 3:   7        Y        G        8        B        H        U        V
Row 4:   9        I        J        0        M        K        O        N
Row 5:   +        P        L        -        .        :        @        ,
Row 6:   POUND    *        ;        HOME     RSHIFT   =        ^        /
Row 7:   1        <-       CTRL     2        SPACE    C=       Q        RUNSTOP
```

Column bitmasks: Col 0 = 0x01, Col 1 = 0x02, Col 2 = 0x04, Col 3 = 0x08, Col 4 = 0x10, Col 5 = 0x20, Col 6 = 0x40, Col 7 = 0x80

---

## SID Filter Cutoff Encoding

The SID filter cutoff frequency is an 11-bit value (0-2047) split across two registers:
- `$D415` (SID.flt_freq low byte): only bits 0-2 are used (3 low bits of cutoff)
- `$D416` (SID.flt_freq high byte): all 8 bits used (8 high bits of cutoff)

c64kit's `sid_filter_apply()` handles this encoding automatically. Just pass a linear 0-2047 value in `sid_filter_t.cutoff`.

---

## Common Mistakes Summary

1. **Sprite data not aligned** - Use `C64KIT_SPRITE_ALIGNED`
2. **Sprite in wrong VIC bank** - Keep data + screen in same 16KB bank
3. **Writing Hz to SID** - Use `sid_note_freq()` / `sid_voice_note_freq()`
4. **Using float/double** - Use `fixed8_t` or `fixed16_t`
5. **Writing ASCII to screen** - Use `text_put_string()` which converts, or `text_put_code()` for raw
6. **Clearing screen every frame** - Erase and redraw only what changed
7. **Forgetting `for(;;){}`** - Programs must loop forever
8. **Reading color RAM location wrong** - It's always $D800
9. **Stack overflow** - Use `stack_guard_check()` to detect
10. **Exceeding frame budget** - Profile with the frame counter
11. **Keyboard ghosting joystick** - Use `input_get_joy_or_keys()` when accepting both inputs
12. **SID filter cutoff as raw register** - Pass linear 0-2047, let `sid_filter_apply()` encode the split
