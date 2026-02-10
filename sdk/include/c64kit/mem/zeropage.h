/**
 * c64kit - Zero Page Allocator
 *
 * Macros for allocating zero page variables with conflict detection.
 * Zero page (addresses $02-$FF) is precious on the 6502 -- it's the
 * only memory range with direct addressing modes.
 *
 * SDK reserves $02-$0F for internal use.
 * User code can allocate from $10-$8F (128 bytes).
 * $90-$FF is used by Kernal/BASIC (even when unmapped, some locations are special).
 */
#ifndef C64KIT_ZEROPAGE_H
#define C64KIT_ZEROPAGE_H

#include <stdint.h>

/* ── SDK zero page region ────────────────────────────────────── */

#define C64KIT_ZP_SDK_START   0x02
#define C64KIT_ZP_SDK_END     0x0F

/* SDK internal ZP usage */
#define C64KIT_ZP_FRAME_COUNT 0x02  /* 1 byte: frame counter (lo) */
#define C64KIT_ZP_FRAME_HI    0x03  /* 1 byte: frame counter (hi) */
#define C64KIT_ZP_TEMP0       0x04  /* 2 bytes: temp pointer 0 */
#define C64KIT_ZP_TEMP1       0x06  /* 2 bytes: temp pointer 1 */
#define C64KIT_ZP_IRQ_FLAG    0x08  /* 1 byte: frame-ready flag */

/* ── User zero page region ───────────────────────────────────── */

#define C64KIT_ZP_USER_START  0x10
#define C64KIT_ZP_USER_END    0x8F

/**
 * Declare a zero page variable.
 * Usage: ZP_VAR(uint8_t, my_counter, 0x10)
 * This creates a pointer to the zero page address that the compiler
 * can optimize to use direct ZP addressing.
 */
#define ZP_VAR(type, name, addr) \
    static volatile type *const name = (volatile type *)(addr)

/**
 * Declare a zero page pointer (16-bit, little-endian).
 * Usage: ZP_PTR(my_ptr, 0x12)
 * Occupies 2 bytes at the given address.
 */
#define ZP_PTR(name, addr) \
    static volatile uint16_t *const name = (volatile uint16_t *)(addr)

#endif /* C64KIT_ZEROPAGE_H */
