/**
 * c64kit - Raster timing implementation
 *
 * Uses raster-line crossing polling to provide stable frame pacing without
 * installing a custom IRQ handler.
 */
#include <c64.h>
#include <c64kit/game/raster.h>

static uint16_t g_target_line = 251;
static uint16_t g_last_line = 0;
static uint16_t g_frame_counter = 0;
static uint8_t g_frame_ready = 0;
static uint8_t g_armed = 0;

static uint16_t raster_current_line(void) {
    return ((uint16_t)(VIC.ctrl1 & 0x80u) << 1) | VIC.rasterline;
}

static uint16_t raster_normalize_line(uint16_t line) {
    while (line >= C64KIT_RASTER_LINES) {
        line -= C64KIT_RASTER_LINES;
    }
    return line;
}

static void raster_poll_frame(void) {
    uint16_t line = raster_current_line();

    if (line < g_target_line) {
        g_armed = 1;
    }

    if (g_armed && line >= g_target_line) {
        g_armed = 0;
        g_last_line = line;
        ++g_frame_counter;
        g_frame_ready = 1;
    }
}

void raster_init(uint16_t raster_line, raster_frame_fn_t frame_fn) {
    (void)frame_fn;

    g_target_line = raster_normalize_line(raster_line);
    g_last_line = 0;
    g_frame_counter = 0;
    g_frame_ready = 0;

    g_armed = raster_current_line() < g_target_line ? 1 : 0;
}

void raster_shutdown(void) {
    /* No IRQ state to restore in polling mode. */
}

void raster_set_target_line(uint16_t raster_line) {
    g_target_line = raster_normalize_line(raster_line);
}

uint16_t raster_get_target_line(void) {
    return g_target_line;
}

uint8_t raster_consume_frame_flag(void) {
    raster_poll_frame();

    {
        uint8_t ready = g_frame_ready;
        g_frame_ready = 0;
        return ready;
    }
}

uint16_t raster_get_frame_counter(void) {
    raster_poll_frame();
    return g_frame_counter;
}

uint16_t raster_get_last_irq_line(void) {
    raster_poll_frame();
    return g_last_line;
}
