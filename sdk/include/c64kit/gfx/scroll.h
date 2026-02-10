/**
 * c64kit - Scroll engine API
 */
#ifndef C64KIT_SCROLL_H
#define C64KIT_SCROLL_H

#include <stdint.h>

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t width;
    uint8_t height;
} scroll_region_t;

void scroll_set_region(const scroll_region_t *region);
void scroll_set_position(uint16_t x_pixels, uint16_t y_pixels);
void scroll_step_x(int8_t delta);
void scroll_step_y(int8_t delta);
void scroll_apply(void);

uint16_t scroll_get_x(void);
uint16_t scroll_get_y(void);

#endif /* C64KIT_SCROLL_H */
