/**
 * c64kit - Scroll engine implementation
 */
#include <c64kit/gfx/scroll.h>
#include <c64kit/hw/vic.h>

static scroll_region_t g_region = {
    .x = 0,
    .y = 0,
    .width = 40,
    .height = 25,
};

static uint16_t g_scroll_x = 0;
static uint16_t g_scroll_y = 0;

void scroll_set_region(const scroll_region_t *region) {
    if (!region) {
        return;
    }
    g_region = *region;
}

void scroll_set_position(uint16_t x_pixels, uint16_t y_pixels) {
    g_scroll_x = x_pixels;
    g_scroll_y = y_pixels;
}

void scroll_step_x(int8_t delta) {
    g_scroll_x = (uint16_t)(g_scroll_x + delta);
}

void scroll_step_y(int8_t delta) {
    g_scroll_y = (uint16_t)(g_scroll_y + delta);
}

void scroll_apply(void) {
    (void)g_region;
    vic_set_xscroll((uint8_t)(g_scroll_x & 0x07u));
    vic_set_yscroll((uint8_t)(g_scroll_y & 0x07u));
}

uint16_t scroll_get_x(void) {
    return g_scroll_x;
}

uint16_t scroll_get_y(void) {
    return g_scroll_y;
}
