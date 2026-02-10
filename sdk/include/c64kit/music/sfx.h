/**
 * c64kit - SID SFX engine
 */
#ifndef C64KIT_MUSIC_SFX_H
#define C64KIT_MUSIC_SFX_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t frequency;
    uint16_t pulse_width;
    uint8_t ctrl;
    uint8_t ad;
    uint8_t sr;
    uint8_t duration_frames;
} sfx_step_t;

typedef struct {
    const sfx_step_t *steps;
    uint8_t step_count;
    uint8_t priority;
    uint8_t voice;
} sfx_t;

void sfx_init(void);
void sfx_set_default_voice(uint8_t voice);
bool sfx_trigger(const sfx_t *effect);
void sfx_tick(void);
bool sfx_is_active(void);
uint8_t sfx_current_priority(void);

#endif /* C64KIT_MUSIC_SFX_H */
