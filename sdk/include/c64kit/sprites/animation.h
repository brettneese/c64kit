/**
 * c64kit - Sprite animation helpers
 */
#ifndef C64KIT_SPRITE_ANIMATION_H
#define C64KIT_SPRITE_ANIMATION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SPRITE_ANIM_ONCE = 0,
    SPRITE_ANIM_LOOP = 1,
    SPRITE_ANIM_PING_PONG = 2,
} sprite_anim_mode_t;

typedef struct {
    const uint16_t *frames;
    uint8_t frame_count;
    uint8_t ticks_per_frame;
    sprite_anim_mode_t mode;

    uint8_t current_frame;
    uint8_t tick;
    int8_t direction;
    bool finished;
} sprite_animation_t;

static inline void sprite_anim_init(sprite_animation_t *anim,
                                    const uint16_t *frames,
                                    uint8_t frame_count,
                                    uint8_t ticks_per_frame,
                                    sprite_anim_mode_t mode) {
    anim->frames = frames;
    anim->frame_count = frame_count;
    anim->ticks_per_frame = ticks_per_frame ? ticks_per_frame : 1;
    anim->mode = mode;
    anim->current_frame = 0;
    anim->tick = 0;
    anim->direction = 1;
    anim->finished = false;
}

static inline void sprite_anim_reset(sprite_animation_t *anim) {
    anim->current_frame = 0;
    anim->tick = 0;
    anim->direction = 1;
    anim->finished = false;
}

static inline uint16_t sprite_anim_current_frame(const sprite_animation_t *anim) {
    if (!anim->frames || anim->frame_count == 0) {
        return 0;
    }
    return anim->frames[anim->current_frame];
}

static inline uint16_t sprite_anim_tick(sprite_animation_t *anim) {
    if (!anim->frames || anim->frame_count == 0) {
        return 0;
    }

    if (anim->finished) {
        return anim->frames[anim->current_frame];
    }

    ++anim->tick;
    if (anim->tick < anim->ticks_per_frame) {
        return anim->frames[anim->current_frame];
    }

    anim->tick = 0;

    if (anim->mode == SPRITE_ANIM_PING_PONG) {
        int16_t next = (int16_t)anim->current_frame + anim->direction;

        if (next >= (int16_t)anim->frame_count) {
            anim->direction = -1;
            next = (int16_t)anim->frame_count - 2;
        } else if (next < 0) {
            anim->direction = 1;
            next = 1;
        }

        if (anim->frame_count <= 1) {
            next = 0;
        }

        anim->current_frame = (uint8_t)next;
        return anim->frames[anim->current_frame];
    }

    ++anim->current_frame;
    if (anim->current_frame >= anim->frame_count) {
        if (anim->mode == SPRITE_ANIM_LOOP) {
            anim->current_frame = 0;
        } else {
            anim->current_frame = (uint8_t)(anim->frame_count - 1);
            anim->finished = true;
        }
    }

    return anim->frames[anim->current_frame];
}

#endif /* C64KIT_SPRITE_ANIMATION_H */
