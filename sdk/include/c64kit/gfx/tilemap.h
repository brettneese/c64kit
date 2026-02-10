/**
 * c64kit - Tile map API
 */
#ifndef C64KIT_TILEMAP_H
#define C64KIT_TILEMAP_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t width;
    uint16_t height;
    const uint8_t *tiles;
    const uint8_t *colors;
    const uint8_t *collision;
} tilemap_t;

void tilemap_init(tilemap_t *map,
                  uint16_t width,
                  uint16_t height,
                  const uint8_t *tiles,
                  const uint8_t *colors,
                  const uint8_t *collision);

uint8_t tilemap_get_tile(const tilemap_t *map, uint16_t x, uint16_t y);
bool tilemap_collides(const tilemap_t *map, uint16_t x, uint16_t y);

void tilemap_render(const tilemap_t *map,
                    uint16_t map_x,
                    uint16_t map_y,
                    uint8_t screen_x,
                    uint8_t screen_y,
                    uint8_t width,
                    uint8_t height,
                    volatile uint8_t *screen_ram,
                    volatile uint8_t *color_ram);

#endif /* C64KIT_TILEMAP_H */
