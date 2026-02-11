/**
 * c64kit - SID voice abstraction
 */
#ifndef C64KIT_MUSIC_VOICE_H
#define C64KIT_MUSIC_VOICE_H

#include <stdbool.h>
#include <stdint.h>

#include "../hw/sid.h"

typedef struct {
    sid_waveform_t waveform;
    sid_attack_t attack;
    sid_decay_t decay;
    uint8_t sustain;
    sid_release_t release;
    uint16_t frequency;
    uint16_t pulse_width;
} sid_voice_t;

typedef enum {
    SID_FILTER_MODE_LOW_PASS = 0x10,
    SID_FILTER_MODE_BAND_PASS = 0x20,
    SID_FILTER_MODE_HIGH_PASS = 0x40,
} sid_filter_mode_t;

typedef struct {
    uint16_t cutoff;          /**< Linear 0-2047. Encoding for SID's split
                                   register ($D415/$D416) is handled internally. */
    uint8_t resonance;        /**< 0-15. */
    sid_filter_mode_t mode;
    bool route_voice1;
    bool route_voice2;
    bool route_voice3;
} sid_filter_t;

void sid_voice_play(uint8_t voice, const sid_voice_t *config);
void sid_voice_stop(uint8_t voice);
void sid_voice_set_frequency(uint8_t voice, uint16_t frequency);
uint16_t sid_voice_note_freq(sid_note_t note);
void sid_voice_set_master_volume(uint8_t volume);
void sid_filter_apply(const sid_filter_t *filter);

#endif /* C64KIT_MUSIC_VOICE_H */
