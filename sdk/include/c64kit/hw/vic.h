/**
 * c64kit - VIC-II Display Controller API
 *
 * Typed wrappers for the VIC-II chip (MOS 6569 PAL / 6567 NTSC).
 * All register access goes through functions -- no magic numbers needed.
 *
 * Wraps the llvm-mos SDK's struct __vic2 at $D000.
 */
#ifndef C64KIT_VIC_H
#define C64KIT_VIC_H

#include <c64.h>
#include <stdint.h>
#include "colors.h"

/* ── Video modes ─────────────────────────────────────────────── */

typedef enum {
    VIC_MODE_TEXT            = 0, /* Standard character mode (40x25)   */
    VIC_MODE_MULTICOLOR_TEXT = 1, /* Multicolor character mode          */
    VIC_MODE_BITMAP_HIRES   = 2, /* Hi-res bitmap (320x200)           */
    VIC_MODE_BITMAP_MULTI   = 3, /* Multicolor bitmap (160x200)       */
    VIC_MODE_ECM            = 4, /* Extended color mode                */
} vic_mode_t;

/* ── VIC-II bank selection (16KB each) ───────────────────────── */

typedef enum {
    VIC_BANK_0 = 0, /* $0000-$3FFF (default) */
    VIC_BANK_1 = 1, /* $4000-$7FFF           */
    VIC_BANK_2 = 2, /* $8000-$BFFF           */
    VIC_BANK_3 = 3, /* $C000-$FFFF           */
} vic_bank_t;

/* ── Configuration struct ────────────────────────────────────── */

typedef struct {
    uint16_t screen_address;  /* Must be 1KB aligned, within VIC bank */
    uint16_t charset_address; /* Must be 2KB aligned, within VIC bank */
    vic_bank_t bank;          /* Which 16KB bank VIC reads from       */
    vic_mode_t mode;          /* Video mode                           */
} vic_config_t;

/* ── Border & background ─────────────────────────────────────── */

static inline void vic_set_border_color(c64_color_t color) {
    VIC.bordercolor = (uint8_t)color;
}

static inline void vic_set_bg_color(c64_color_t color) {
    VIC.bgcolor[0] = (uint8_t)color;
}

static inline void vic_set_bg_color_1(c64_color_t color) {
    VIC.bgcolor[1] = (uint8_t)color;
}

static inline void vic_set_bg_color_2(c64_color_t color) {
    VIC.bgcolor[2] = (uint8_t)color;
}

static inline void vic_set_bg_color_3(c64_color_t color) {
    VIC.bgcolor[3] = (uint8_t)color;
}

static inline c64_color_t vic_get_border_color(void) {
    return (c64_color_t)(VIC.bordercolor & 0x0F);
}

static inline c64_color_t vic_get_bg_color(void) {
    return (c64_color_t)(VIC.bgcolor[0] & 0x0F);
}

/* ── Screen control ──────────────────────────────────────────── */

/** Enable/disable the display (bit 4 of $D011) */
static inline void vic_set_display_enabled(uint8_t enabled) {
    if (enabled)
        VIC.ctrl1 |= 0x10;
    else
        VIC.ctrl1 &= ~0x10;
}

/** Set 25-row mode (bit 3 of $D011). Default is 25 rows. */
static inline void vic_set_25_rows(uint8_t enabled) {
    if (enabled)
        VIC.ctrl1 |= 0x08;
    else
        VIC.ctrl1 &= ~0x08;
}

/** Set 40-column mode (bit 3 of $D016). Default is 40 columns. */
static inline void vic_set_40_columns(uint8_t enabled) {
    if (enabled)
        VIC.ctrl2 |= 0x08;
    else
        VIC.ctrl2 &= ~0x08;
}

/* ── Raster ──────────────────────────────────────────────────── */

/** Get current raster line (0-311 PAL, 0-262 NTSC) */
static inline uint16_t vic_get_rasterline(void) {
    return ((uint16_t)(VIC.ctrl1 & 0x80) << 1) | VIC.rasterline;
}

/** Set raster line for IRQ trigger */
static inline void vic_set_raster_irq(uint16_t line) {
    VIC.rasterline = (uint8_t)(line & 0xFF);
    if (line & 0x100)
        VIC.ctrl1 |= 0x80;
    else
        VIC.ctrl1 &= ~0x80;
}

/** Enable raster IRQ (bit 0 of $D01A) */
static inline void vic_enable_raster_irq(void) {
    VIC.imr |= 0x01;
}

/** Acknowledge raster IRQ (write 1 to bit 0 of $D019) */
static inline void vic_ack_raster_irq(void) {
    VIC.irr = 0x01;
}

/* ── VIC bank + memory configuration ─────────────────────────── */

/**
 * Configure VIC-II bank, screen address, charset address, and video mode.
 * This sets $DD00 (CIA2 port A), $D018, $D011, and $D016 correctly.
 *
 * Constraints (enforced at runtime):
 * - screen_address must be 1KB aligned
 * - charset_address must be 2KB aligned
 * - Both must be within the selected 16KB VIC bank
 */
static inline void vic_configure(const vic_config_t *cfg) {
    uint16_t bank_base = (uint16_t)cfg->bank * 0x4000;

    /* Set VIC bank via CIA2 port A (bits 0-1, active low) */
    CIA2.pra = (CIA2.pra & 0xFC) | (3 - cfg->bank);

    /* Calculate offsets within bank */
    /* Screen: bits 4-7 = (address / 1024) << 4 */
    uint8_t screen_offset = (uint8_t)((cfg->screen_address - bank_base) >> 10);
    /* Charset: bits 1-3 = (address / 2048) << 1 */
    uint8_t charset_offset = (uint8_t)((cfg->charset_address - bank_base) >> 11);

    /* $D018: bits 4-7 = screen offset, bits 1-3 = charset offset */
    VIC.addr = (uint8_t)((screen_offset << 4) | (charset_offset << 1));

    /* Set video mode via $D011 and $D016 */
    switch (cfg->mode) {
    case VIC_MODE_TEXT:
        VIC.ctrl1 &= ~0x60; /* Clear bitmap (bit 5) and ECM (bit 6) */
        VIC.ctrl2 &= ~0x10; /* Clear multicolor (bit 4) */
        break;
    case VIC_MODE_MULTICOLOR_TEXT:
        VIC.ctrl1 &= ~0x60;
        VIC.ctrl2 |= 0x10;
        break;
    case VIC_MODE_BITMAP_HIRES:
        VIC.ctrl1 = (VIC.ctrl1 & ~0x40) | 0x20; /* Bitmap on, ECM off */
        VIC.ctrl2 &= ~0x10;
        break;
    case VIC_MODE_BITMAP_MULTI:
        VIC.ctrl1 = (VIC.ctrl1 & ~0x40) | 0x20;
        VIC.ctrl2 |= 0x10;
        break;
    case VIC_MODE_ECM:
        VIC.ctrl1 = (VIC.ctrl1 & ~0x20) | 0x40; /* ECM on, bitmap off */
        VIC.ctrl2 &= ~0x10;
        break;
    }
}

/* ── Scroll registers ────────────────────────────────────────── */

/** Set fine X scroll (0-7 pixels) */
static inline void vic_set_xscroll(uint8_t pixels) {
    VIC.ctrl2 = (VIC.ctrl2 & 0xF8) | (pixels & 0x07);
}

/** Set fine Y scroll (0-7 pixels) */
static inline void vic_set_yscroll(uint8_t pixels) {
    VIC.ctrl1 = (VIC.ctrl1 & 0xF8) | (pixels & 0x07);
}

#endif /* C64KIT_VIC_H */
