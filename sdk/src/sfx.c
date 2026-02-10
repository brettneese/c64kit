/**
 * c64kit - SID SFX engine implementation
 */
#include <c64.h>
#include <c64kit/music/sfx.h>

static const sfx_t *g_current = 0;
static const sfx_t *g_queued = 0;
static uint8_t g_voice = 2;
static uint8_t g_step_index = 0;
static uint8_t g_step_timer = 0;

static volatile struct __sid_voice *sfx_voice(uint8_t voice) {
    switch (voice) {
    case 0:
        return &SID.v1;
    case 1:
        return &SID.v2;
    case 2:
    default:
        return &SID.v3;
    }
}

static void sfx_apply_step(const sfx_step_t *step, uint8_t voice) {
    volatile struct __sid_voice *v = sfx_voice(voice);
    v->freq = step->frequency;
    v->pw = (uint16_t)(step->pulse_width & 0x0FFFu);
    v->ad = step->ad;
    v->sr = step->sr;
    v->ctrl = step->ctrl;
}

static void sfx_start(const sfx_t *effect) {
    if (!effect || !effect->steps || effect->step_count == 0) {
        g_current = 0;
        g_step_index = 0;
        g_step_timer = 0;
        return;
    }

    g_current = effect;
    g_step_index = 0;
    g_step_timer = effect->steps[0].duration_frames;
    sfx_apply_step(&effect->steps[0], effect->voice <= 2 ? effect->voice : g_voice);
}

void sfx_init(void) {
    g_current = 0;
    g_queued = 0;
    g_voice = 2;
    g_step_index = 0;
    g_step_timer = 0;
}

void sfx_set_default_voice(uint8_t voice) {
    if (voice <= 2) {
        g_voice = voice;
    }
}

bool sfx_trigger(const sfx_t *effect) {
    if (!effect || !effect->steps || effect->step_count == 0) {
        return false;
    }

    if (!g_current) {
        sfx_start(effect);
        return true;
    }

    if (effect->priority >= g_current->priority) {
        sfx_start(effect);
        return true;
    }

    if (!g_queued || effect->priority > g_queued->priority) {
        g_queued = effect;
        return true;
    }

    return false;
}

void sfx_tick(void) {
    if (!g_current) {
        if (g_queued) {
            const sfx_t *queued = g_queued;
            g_queued = 0;
            sfx_start(queued);
        }
        return;
    }

    if (g_step_timer > 0) {
        --g_step_timer;
    }

    if (g_step_timer > 0) {
        return;
    }

    ++g_step_index;
    if (g_step_index >= g_current->step_count) {
        volatile struct __sid_voice *v = sfx_voice(g_current->voice <= 2 ? g_current->voice : g_voice);
        v->ctrl &= (uint8_t)~0x01u;
        g_current = 0;
        g_step_index = 0;
        if (g_queued) {
            const sfx_t *queued = g_queued;
            g_queued = 0;
            sfx_start(queued);
        }
        return;
    }

    g_step_timer = g_current->steps[g_step_index].duration_frames;
    sfx_apply_step(
        &g_current->steps[g_step_index],
        g_current->voice <= 2 ? g_current->voice : g_voice
    );
}

bool sfx_is_active(void) {
    return g_current != 0;
}

uint8_t sfx_current_priority(void) {
    if (!g_current) {
        return 0;
    }
    return g_current->priority;
}
