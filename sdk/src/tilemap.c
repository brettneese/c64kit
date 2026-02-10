/**
 * c64kit - Tile map implementation
 */
#include <c64.h>
#include <c64kit/gfx/text.h>
#include <c64kit/gfx/tilemap.h>

void tilemap_init(tilemap_t *map,
                  uint16_t width,
                  uint16_t height,
                  const uint8_t *tiles,
                  const uint8_t *colors,
                  const uint8_t *collision) {
    if (!map) {
        return;
    }

    map->width = width;
    map->height = height;
    map->tiles = tiles;
    map->colors = colors;
    map->collision = collision;
}

uint8_t tilemap_get_tile(const tilemap_t *map, uint16_t x, uint16_t y) {
    if (!map || !map->tiles || x >= map->width || y >= map->height) {
        return 0;
    }
    return map->tiles[(uint32_t)y * map->width + x];
}

bool tilemap_collides(const tilemap_t *map, uint16_t x, uint16_t y) {
    if (!map || !map->collision || x >= map->width || y >= map->height) {
        return false;
    }
    return map->collision[(uint32_t)y * map->width + x] != 0;
}

void tilemap_render(const tilemap_t *map,
                    uint16_t map_x,
                    uint16_t map_y,
                    uint8_t screen_x,
                    uint8_t screen_y,
                    uint8_t width,
                    uint8_t height,
                    volatile uint8_t *screen_ram,
                    volatile uint8_t *color_ram) {
    uint16_t map_width;
    uint16_t map_height;

    if (!map || !screen_ram || !map->tiles) {
        return;
    }

    if (map->width == 0 || map->height == 0) {
        return;
    }

    map_width = map->width;
    map_height = map->height;

    if (!color_ram) {
        color_ram = COLOR_RAM;
    }

    for (uint8_t row = 0; row < height; ++row) {
        for (uint8_t col = 0; col < width; ++col) {
            uint16_t mx = (uint16_t)((map_x + col) % map_width);
            uint16_t my = (uint16_t)((map_y + row) % map_height);
            uint8_t tile = map->tiles[(uint32_t)my * map_width + mx];
            uint8_t color = map->colors ? map->colors[(uint32_t)my * map_width + mx] : 1;

            uint16_t screen_offset = (uint16_t)(screen_y + row) * C64KIT_SCREEN_WIDTH + (uint16_t)(screen_x + col);
            screen_ram[screen_offset] = tile;
            color_ram[screen_offset] = (uint8_t)(color & 0x0Fu);
        }
    }
}
