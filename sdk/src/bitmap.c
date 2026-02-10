/**
 * c64kit - Bitmap mode implementation
 */
#include <c64.h>
#include <c64kit/gfx/bitmap.h>

void bitmap_enable(const bitmap_config_t *config) {
    vic_config_t vic_cfg;

    if (!config) {
        return;
    }

    vic_cfg.screen_address = config->screen_address;
    vic_cfg.charset_address = config->bitmap_address;
    vic_cfg.bank = config->bank;
    vic_cfg.mode = (config->mode == BITMAP_MODE_MULTICOLOR)
        ? VIC_MODE_BITMAP_MULTI
        : VIC_MODE_BITMAP_HIRES;

    vic_configure(&vic_cfg);
}

void bitmap_disable(void) {
    /* Return to default text mode mapping. */
    vic_config_t vic_cfg;
    vic_cfg.screen_address = 0x0400;
    vic_cfg.charset_address = 0x1000;
    vic_cfg.bank = VIC_BANK_0;
    vic_cfg.mode = VIC_MODE_TEXT;
    vic_configure(&vic_cfg);
}

void bitmap_load(const uint8_t *bitmap_data,
                 uint16_t bitmap_size,
                 uint16_t bitmap_address,
                 const uint8_t *screen_data,
                 uint16_t screen_size,
                 uint16_t screen_address,
                 const uint8_t *color_data,
                 uint16_t color_size) {
    volatile uint8_t *bitmap_dest = (volatile uint8_t *)bitmap_address;
    volatile uint8_t *screen_dest = (volatile uint8_t *)screen_address;

    if (bitmap_data) {
        for (uint16_t i = 0; i < bitmap_size; ++i) {
            bitmap_dest[i] = bitmap_data[i];
        }
    }

    if (screen_data) {
        for (uint16_t i = 0; i < screen_size; ++i) {
            screen_dest[i] = screen_data[i];
        }
    }

    if (color_data) {
        for (uint16_t i = 0; i < color_size; ++i) {
            COLOR_RAM[i] = color_data[i] & 0x0Fu;
        }
    }
}
