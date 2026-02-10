/**
 * c64kit - Memory Layout Constants
 *
 * Well-known C64 memory addresses as named constants.
 * Use these instead of raw hex addresses.
 */
#ifndef C64KIT_LAYOUT_H
#define C64KIT_LAYOUT_H

#include <stdint.h>

/* ── Zero Page ───────────────────────────────────────────────── */

#define C64_ZP_START         0x0002
#define C64_ZP_END           0x00FF

/* ── Stack ───────────────────────────────────────────────────── */

#define C64_STACK_START      0x0100
#define C64_STACK_END        0x01FF

/* ── Screen Memory ───────────────────────────────────────────── */

#define C64_DEFAULT_SCREEN   0x0400
#define C64_SCREEN_SIZE      1000   /* 40 x 25 */
#define C64_COLOR_RAM        0xD800

/* ── Sprite Pointers ─────────────────────────────────────────── */

/** Sprite pointers are at end of screen RAM (screen_base + $03F8) */
#define C64_SPRITE_PTR_BASE  0x07F8  /* For default screen at $0400 */

/** Convert a data address to a sprite pointer value */
#define C64_SPRITE_PTR(addr) ((uint8_t)((addr) / 64))

/* ── Character ROM / RAM ─────────────────────────────────────── */

#define C64_CHAR_ROM         0xD000  /* Visible when banking in char ROM */
#define C64_DEFAULT_CHARSET  0x1000  /* VIC sees char ROM here in bank 0 */

/* ── I/O Area ────────────────────────────────────────────────── */

#define C64_VIC_BASE         0xD000
#define C64_SID_BASE         0xD400
#define C64_COLOR_RAM_BASE   0xD800
#define C64_CIA1_BASE        0xDC00
#define C64_CIA2_BASE        0xDD00

/* ── BASIC and Kernal ROM ────────────────────────────────────── */

#define C64_BASIC_ROM_START  0xA000
#define C64_BASIC_ROM_END    0xBFFF
#define C64_KERNAL_ROM_START 0xE000
#define C64_KERNAL_ROM_END   0xFFFF

/* ── VIC Bank boundaries ─────────────────────────────────────── */

#define C64_VIC_BANK_SIZE    0x4000  /* 16KB per bank */
#define C64_VIC_BANK_0       0x0000
#define C64_VIC_BANK_1       0x4000
#define C64_VIC_BANK_2       0x8000
#define C64_VIC_BANK_3       0xC000

/* ── Processor port (memory banking) ─────────────────────────── */

#define C64_PROCESSOR_PORT   0x0001

/** Bank out BASIC ROM, keep Kernal + I/O */
static inline void mem_bank_out_basic(void) {
    *(volatile uint8_t *)C64_PROCESSOR_PORT =
        (*(volatile uint8_t *)C64_PROCESSOR_PORT & 0xF8) | 0x06;
}

/** Bank out both BASIC and Kernal ROMs (I/O still visible) */
static inline void mem_bank_out_roms(void) {
    *(volatile uint8_t *)C64_PROCESSOR_PORT =
        (*(volatile uint8_t *)C64_PROCESSOR_PORT & 0xF8) | 0x05;
}

/** Restore default banking (BASIC + Kernal + I/O) */
static inline void mem_bank_default(void) {
    *(volatile uint8_t *)C64_PROCESSOR_PORT =
        (*(volatile uint8_t *)C64_PROCESSOR_PORT & 0xF8) | 0x07;
}

#endif /* C64KIT_LAYOUT_H */
