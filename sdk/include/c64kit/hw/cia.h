/**
 * c64kit - CIA Chip API
 *
 * Typed wrappers for the two 6526 CIA chips.
 * CIA1 ($DC00): keyboard, joystick, IRQ timer
 * CIA2 ($DD00): serial bus, VIC bank, NMI timer
 *
 * Wraps the llvm-mos SDK's struct __6526 at $DC00 and $DD00.
 */
#ifndef C64KIT_CIA_H
#define C64KIT_CIA_H

#include <c64.h>
#include <stdbool.h>
#include <stdint.h>

/* ── Joystick port selection ─────────────────────────────────── */

typedef enum {
    JOY_PORT1 = 1,
    JOY_PORT2 = 2,
    JOY_PORT_1 = JOY_PORT1, /* Backward-compatible aliases */
    JOY_PORT_2 = JOY_PORT2,
} joy_port_t;

/* ── Joystick state ──────────────────────────────────────────── */

typedef struct {
    bool up;
    bool down;
    bool left;
    bool right;
    bool fire;
    uint8_t raw; /* Raw register value for advanced use */
} joy_state_t;

/**
 * Read joystick state from the given port.
 * CIA1 port A = joystick port 2, port B = joystick port 1 (yes, they're swapped).
 */
static inline joy_state_t cia_read_joy(joy_port_t port) {
    joy_state_t state = {0};
    uint8_t val;

    if (port == JOY_PORT2) {
        CIA1.ddrb = 0xFF; /* Drive joystick matrix lines on port B */
        CIA1.prb = 0x00;
        CIA1.ddra = 0x00; /* Read port A = joystick 2 */
        val = CIA1.pra;
    } else {
        CIA1.ddra = 0xFF; /* Drive joystick matrix lines on port A */
        CIA1.pra = 0x00;
        CIA1.ddrb = 0x00; /* Read port B = joystick 1 */
        val = CIA1.prb;
    }

    /* Bits are active LOW */
    state.up    = !(val & 0x01);
    state.down  = !(val & 0x02);
    state.left  = !(val & 0x04);
    state.right = !(val & 0x08);
    state.fire  = !(val & 0x10);
    state.raw   = val;

    return state;
}

/* ── CIA Timer control ───────────────────────────────────────── */

typedef enum {
    CIA_TIMER_A = 0,
    CIA_TIMER_B = 1,
} cia_timer_t;

/** Set CIA1 timer A value and start it (one-shot) */
static inline void cia1_set_timer_a(uint16_t cycles) {
    CIA1.ta_lo = (uint8_t)(cycles & 0xFF);
    CIA1.ta_hi = (uint8_t)(cycles >> 8);
    CIA1.cra = 0x09; /* Start, one-shot, count PHI2 */
}

/** Set CIA1 timer A for continuous mode */
static inline void cia1_set_timer_a_continuous(uint16_t cycles) {
    CIA1.ta_lo = (uint8_t)(cycles & 0xFF);
    CIA1.ta_hi = (uint8_t)(cycles >> 8);
    CIA1.cra = 0x01; /* Start, continuous, count PHI2 */
}

/* ── Keyboard scanning ───────────────────────────────────────── */

/**
 * Scan for a specific key.
 * row = keyboard matrix row (0-7), mask = column bit mask.
 * Returns nonzero if the key is pressed.
 *
 * For most games, use the higher-level input API in game/input.h instead.
 */
static inline uint8_t cia_scan_key(uint8_t row, uint8_t mask) {
    CIA1.ddra = 0xFF; /* Port A = output (row select) */
    CIA1.ddrb = 0x00; /* Port B = input (column read)  */
    CIA1.pra = ~(1 << row); /* Select row (active low) */
    return !(CIA1.prb & mask); /* Check column (active low) */
}

/* ── NMI control (CIA2) ──────────────────────────────────────── */

/** Disable all CIA2 NMIs (useful during setup) */
static inline void cia2_disable_nmi(void) {
    CIA2.icr = 0x7F; /* Clear all NMI sources */
    (void)CIA2.icr;   /* Read to acknowledge any pending */
}

#endif /* C64KIT_CIA_H */
