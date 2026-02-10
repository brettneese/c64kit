/**
 * c64kit - Random Number Generator
 *
 * Fast 8-bit and 16-bit LFSR random number generators.
 * Also provides SID noise register access for hardware RNG.
 */
#ifndef C64KIT_RANDOM_H
#define C64KIT_RANDOM_H

#include <c64.h>
#include <stdint.h>

/** LFSR state (non-zero initial seed) */
static uint16_t _rng_state = 0xACE1;

/** Seed the LFSR RNG */
static inline void rng_seed(uint16_t seed) {
    _rng_state = seed ? seed : 0xACE1;
}

/** Get a pseudo-random 8-bit value (Galois LFSR) */
static inline uint8_t rng_next8(void) {
    uint8_t lsb = _rng_state & 1;
    _rng_state >>= 1;
    if (lsb) _rng_state ^= 0xB400;
    return (uint8_t)(_rng_state & 0xFF);
}

/** Get a pseudo-random 16-bit value */
static inline uint16_t rng_next16(void) {
    uint8_t hi = rng_next8();
    uint8_t lo = rng_next8();
    return ((uint16_t)hi << 8) | lo;
}

/**
 * Get a random byte from the SID noise generator.
 * NOTE: SID voice 3 must be configured for noise waveform first.
 * Call sid_init_noise_rng() to set this up.
 */
static inline uint8_t rng_sid_noise(void) {
    return SID.noise;
}

/**
 * Initialize SID voice 3 as a hardware noise source.
 * Sets voice 3 to noise waveform at maximum frequency.
 * Voice 3 output can be muted to not affect audio.
 */
static inline void rng_sid_init(void) {
    SID.v3.freq = 0xFFFF;
    SID.v3.ctrl = 0x80; /* Noise waveform, gate off */
}

#endif /* C64KIT_RANDOM_H */
