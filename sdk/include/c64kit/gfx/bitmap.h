/**
 * c64kit - Bitmap mode API
 */
#ifndef C64KIT_BITMAP_H
#define C64KIT_BITMAP_H

#include <stdint.h>

#include "../hw/vic.h"

typedef enum {
    BITMAP_MODE_HIRES = 0,
    BITMAP_MODE_MULTICOLOR = 1,
} bitmap_mode_t;

typedef struct {
    bitmap_mode_t mode;
    uint16_t bitmap_address;
    uint16_t screen_address;
    vic_bank_t bank;
} bitmap_config_t;

void bitmap_enable(const bitmap_config_t *config);
void bitmap_disable(void);
void bitmap_load(const uint8_t *bitmap_data,
                 uint16_t bitmap_size,
                 uint16_t bitmap_address,
                 const uint8_t *screen_data,
                 uint16_t screen_size,
                 uint16_t screen_address,
                 const uint8_t *color_data,
                 uint16_t color_size);

#endif /* C64KIT_BITMAP_H */
