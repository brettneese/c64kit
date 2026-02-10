/**
 * c64kit - Fixed-Point Math
 *
 * 8.8 and 16.16 fixed-point types for the C64.
 * No floating point -- soft-float on a 1MHz 6502 is catastrophically slow.
 */
#ifndef C64KIT_FIXED_H
#define C64KIT_FIXED_H

#include <stdint.h>

/* ── 8.8 fixed point (16-bit, 8 bits integer + 8 bits fraction) ─ */

typedef int16_t fixed8_t;

#define FIXED8_ONE       256   /* 1.0 in 8.8 */
#define FIXED8_HALF      128   /* 0.5 in 8.8 */

/** Create 8.8 fixed from integer */
static inline fixed8_t fixed8_from_int(int8_t val) {
    return (fixed8_t)val << 8;
}

/** Get integer part of 8.8 fixed */
static inline int8_t fixed8_to_int(fixed8_t val) {
    return (int8_t)(val >> 8);
}

/** Multiply two 8.8 fixed values */
static inline fixed8_t fixed8_mul(fixed8_t a, fixed8_t b) {
    return (fixed8_t)(((int32_t)a * b) >> 8);
}

/** Divide two 8.8 fixed values */
static inline fixed8_t fixed8_div(fixed8_t a, fixed8_t b) {
    return (fixed8_t)(((int32_t)a << 8) / b);
}

/* ── 16.16 fixed point (32-bit, 16 bits integer + 16 bits fraction) ─ */

typedef int32_t fixed16_t;

#define FIXED16_ONE      65536  /* 1.0 in 16.16 */
#define FIXED16_HALF     32768  /* 0.5 in 16.16 */

/** Create 16.16 fixed from integer */
static inline fixed16_t fixed16_from_int(int16_t val) {
    return (fixed16_t)val << 16;
}

/** Get integer part of 16.16 fixed */
static inline int16_t fixed16_to_int(fixed16_t val) {
    return (int16_t)(val >> 16);
}

#endif /* C64KIT_FIXED_H */
