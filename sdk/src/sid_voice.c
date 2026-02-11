/**
 * c64kit - SID voice abstraction implementation
 */
#include <c64.h>
#include <c64kit/music/voice.h>

static volatile struct __sid_voice *sid_select_voice(uint8_t voice) {
    switch (voice) {
    case 0:
        return &SID.v1;
    case 1:
        return &SID.v2;
    case 2:
        return &SID.v3;
    default:
        return 0;
    }
}

void sid_voice_play(uint8_t voice, const sid_voice_t *config) {
    volatile struct __sid_voice *v;

    if (!config) {
        return;
    }

    v = sid_select_voice(voice);
    if (!v) {
        return;
    }

    v->freq = config->frequency;
    v->pw = (uint16_t)(config->pulse_width & 0x0FFFu);
    v->ad = (uint8_t)(((uint8_t)config->attack << 4) | (uint8_t)config->decay);
    v->sr = (uint8_t)(((config->sustain & 0x0Fu) << 4) | (uint8_t)config->release);
    v->ctrl = (uint8_t)config->waveform | 0x01u;
}

void sid_voice_stop(uint8_t voice) {
    volatile struct __sid_voice *v = sid_select_voice(voice);
    if (!v) {
        return;
    }
    v->ctrl &= (uint8_t)~0x01u;
}

void sid_voice_set_frequency(uint8_t voice, uint16_t frequency) {
    volatile struct __sid_voice *v = sid_select_voice(voice);
    if (!v) {
        return;
    }
    v->freq = frequency;
}

uint16_t sid_voice_note_freq(sid_note_t note) {
    return sid_note_freq(note);
}

void sid_voice_set_master_volume(uint8_t volume) {
    SID.amp = (uint8_t)((SID.amp & 0xF0u) | (volume & 0x0Fu));
}

void sid_filter_apply(const sid_filter_t *filter) {
    uint8_t route = 0;

    if (!filter) {
        return;
    }

    /* Filter frequency is 11-bit (0-2047).
     * SID register layout: $D415 = low 3 bits, $D416 = high 8 bits.
     * We must encode the value into this split format. */
    {
        uint16_t fc = filter->cutoff;
        if (fc > 2047u) fc = 2047u;
        uint8_t fc_lo = (uint8_t)(fc & 0x07u);
        uint8_t fc_hi = (uint8_t)((fc >> 3) & 0xFFu);
        SID.flt_freq = (uint16_t)fc_lo | ((uint16_t)fc_hi << 8);
    }

    if (filter->route_voice1) {
        route |= 0x01u;
    }
    if (filter->route_voice2) {
        route |= 0x02u;
    }
    if (filter->route_voice3) {
        route |= 0x04u;
    }

    /* Filter control: resonance (bits 4-7) + routing (bits 0-3) */
    SID.flt_ctrl = (uint8_t)(((filter->resonance & 0x0Fu) << 4) | route);
    /* Amplitude: mode (bits 4-7) + volume (bits 0-3, preserve existing) */
    SID.amp = (uint8_t)((SID.amp & 0x0Fu) | (uint8_t)filter->mode);
}
