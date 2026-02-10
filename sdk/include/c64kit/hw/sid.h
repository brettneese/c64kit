/**
 * c64kit - SID Sound Chip API
 *
 * Typed wrappers for the SID chip (MOS 6581/8580).
 * Named enums for every parameter -- no magic bit manipulation needed.
 *
 * Wraps the llvm-mos SDK's struct __sid at $D400.
 */
#ifndef C64KIT_SID_H
#define C64KIT_SID_H

#include <c64.h>
#include <stdint.h>

/* ── Waveform types ──────────────────────────────────────────── */

typedef enum {
    SID_WAVE_TRIANGLE  = 0x10,
    SID_WAVE_SAWTOOTH  = 0x20,
    SID_WAVE_PULSE     = 0x40,
    SID_WAVE_NOISE     = 0x80,
} sid_waveform_t;

/* ── ADSR values ─────────────────────────────────────────────── */

/** Attack rates (approximate times to peak volume) */
typedef enum {
    SID_ATTACK_2MS    = 0,
    SID_ATTACK_8MS    = 1,
    SID_ATTACK_16MS   = 2,
    SID_ATTACK_24MS   = 3,
    SID_ATTACK_38MS   = 4,
    SID_ATTACK_56MS   = 5,
    SID_ATTACK_68MS   = 6,
    SID_ATTACK_80MS   = 7,
    SID_ATTACK_100MS  = 8,
    SID_ATTACK_250MS  = 9,
    SID_ATTACK_500MS  = 10,
    SID_ATTACK_800MS  = 11,
    SID_ATTACK_1S     = 12,
    SID_ATTACK_3S     = 13,
    SID_ATTACK_5S     = 14,
    SID_ATTACK_8S     = 15,
} sid_attack_t;

/** Decay rates (approximate times from peak to sustain level) */
typedef enum {
    SID_DECAY_6MS     = 0,
    SID_DECAY_24MS    = 1,
    SID_DECAY_48MS    = 2,
    SID_DECAY_72MS    = 3,
    SID_DECAY_114MS   = 4,
    SID_DECAY_168MS   = 5,
    SID_DECAY_204MS   = 6,
    SID_DECAY_240MS   = 7,
    SID_DECAY_300MS   = 8,
    SID_DECAY_750MS   = 9,
    SID_DECAY_1500MS  = 10,
    SID_DECAY_2400MS  = 11,
    SID_DECAY_3S      = 12,
    SID_DECAY_9S      = 13,
    SID_DECAY_15S     = 14,
    SID_DECAY_24S     = 15,
} sid_decay_t;

/** Release rates (same timing as decay) */
typedef enum {
    SID_RELEASE_6MS    = 0,
    SID_RELEASE_24MS   = 1,
    SID_RELEASE_48MS   = 2,
    SID_RELEASE_72MS   = 3,
    SID_RELEASE_114MS  = 4,
    SID_RELEASE_168MS  = 5,
    SID_RELEASE_204MS  = 6,
    SID_RELEASE_240MS  = 7,
    SID_RELEASE_300MS  = 8,
    SID_RELEASE_750MS  = 9,
    SID_RELEASE_1500MS = 10,
    SID_RELEASE_2400MS = 11,
    SID_RELEASE_3S     = 12,
    SID_RELEASE_9S     = 13,
    SID_RELEASE_15S    = 14,
    SID_RELEASE_24S    = 15,
} sid_release_t;

/* ── Note definitions ────────────────────────────────────────── */

typedef enum {
    /* Octave 0 */
    NOTE_C0 = 0, NOTE_CS0, NOTE_D0, NOTE_DS0, NOTE_E0, NOTE_F0,
    NOTE_FS0, NOTE_G0, NOTE_GS0, NOTE_A0, NOTE_AS0, NOTE_B0,
    /* Octave 1 */
    NOTE_C1, NOTE_CS1, NOTE_D1, NOTE_DS1, NOTE_E1, NOTE_F1,
    NOTE_FS1, NOTE_G1, NOTE_GS1, NOTE_A1, NOTE_AS1, NOTE_B1,
    /* Octave 2 */
    NOTE_C2, NOTE_CS2, NOTE_D2, NOTE_DS2, NOTE_E2, NOTE_F2,
    NOTE_FS2, NOTE_G2, NOTE_GS2, NOTE_A2, NOTE_AS2, NOTE_B2,
    /* Octave 3 */
    NOTE_C3, NOTE_CS3, NOTE_D3, NOTE_DS3, NOTE_E3, NOTE_F3,
    NOTE_FS3, NOTE_G3, NOTE_GS3, NOTE_A3, NOTE_AS3, NOTE_B3,
    /* Octave 4 */
    NOTE_C4, NOTE_CS4, NOTE_D4, NOTE_DS4, NOTE_E4, NOTE_F4,
    NOTE_FS4, NOTE_G4, NOTE_GS4, NOTE_A4, NOTE_AS4, NOTE_B4,
    /* Octave 5 */
    NOTE_C5, NOTE_CS5, NOTE_D5, NOTE_DS5, NOTE_E5, NOTE_F5,
    NOTE_FS5, NOTE_G5, NOTE_GS5, NOTE_A5, NOTE_AS5, NOTE_B5,
    /* Octave 6 */
    NOTE_C6, NOTE_CS6, NOTE_D6, NOTE_DS6, NOTE_E6, NOTE_F6,
    NOTE_FS6, NOTE_G6, NOTE_GS6, NOTE_A6, NOTE_AS6, NOTE_B6,
    /* Octave 7 */
    NOTE_C7, NOTE_CS7, NOTE_D7, NOTE_DS7, NOTE_E7, NOTE_F7,
    NOTE_FS7, NOTE_G7, NOTE_GS7, NOTE_A7, NOTE_AS7, NOTE_B7,
    NOTE_COUNT
} sid_note_t;

/* ── Voice configuration ─────────────────────────────────────── */

typedef struct {
    sid_waveform_t waveform;
    sid_attack_t   attack;
    sid_decay_t    decay;
    uint8_t        sustain;   /* 0-15 */
    sid_release_t  release;
    uint16_t       frequency; /* Use sid_note_freq() */
    uint16_t       pulse_width; /* 0-4095, only for pulse waveform */
} sid_voice_config_t;

/* ── Note frequency table (PAL) ──────────────────────────────── */

/**
 * SID frequency values for musical notes (PAL tuning).
 * Formula: freq_val = note_hz * 16777216 / 985248
 */
extern const uint16_t sid_freq_table[NOTE_COUNT];

/** Get SID frequency value for a note */
static inline uint16_t sid_note_freq(sid_note_t note) {
    if (note >= NOTE_COUNT) return 0;
    return sid_freq_table[note];
}

/* ── Voice control ───────────────────────────────────────────── */

/** Play a voice with the given configuration (voice 0-2) */
static inline void sid_play_voice(uint8_t voice, const sid_voice_config_t *cfg) {
    volatile struct __sid_voice *v;
    switch (voice) {
    case 0: v = &SID.v1; break;
    case 1: v = &SID.v2; break;
    case 2: v = &SID.v3; break;
    default: return;
    }

    /* Set frequency */
    v->freq = cfg->frequency;

    /* Set pulse width (if pulse waveform) */
    v->pw = cfg->pulse_width;

    /* Set ADSR: attack (hi nybble of AD) + decay (lo nybble of AD) */
    v->ad = ((uint8_t)cfg->attack << 4) | (uint8_t)cfg->decay;

    /* Sustain (hi nybble of SR) + release (lo nybble of SR) */
    v->sr = (cfg->sustain << 4) | (uint8_t)cfg->release;

    /* Set waveform + gate on */
    v->ctrl = (uint8_t)cfg->waveform | 0x01;
}

/** Stop a voice (gate off) */
static inline void sid_stop_voice(uint8_t voice) {
    volatile struct __sid_voice *v;
    switch (voice) {
    case 0: v = &SID.v1; break;
    case 1: v = &SID.v2; break;
    case 2: v = &SID.v3; break;
    default: return;
    }
    v->ctrl &= ~0x01; /* Gate off, keep waveform for release phase */
}

/** Set master volume (0-15) */
static inline void sid_set_volume(uint8_t volume) {
    SID.amp = (SID.amp & 0xF0) | (volume & 0x0F);
}

/** Silence the SID (all voices off, volume 0) */
static inline void sid_silence(void) {
    SID.amp = 0;
    SID.v1.ctrl = 0;
    SID.v2.ctrl = 0;
    SID.v3.ctrl = 0;
}

#endif /* C64KIT_SID_H */
