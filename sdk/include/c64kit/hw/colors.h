/**
 * c64kit - C64 Color Constants
 *
 * Named constants for all 16 C64 colors. Use these instead of raw numbers.
 * These match the llvm-mos SDK color values from <c64.h>.
 */
#ifndef C64KIT_COLORS_H
#define C64KIT_COLORS_H

#include <stdint.h>

/** C64 color palette (16 colors, 0-15) */
typedef enum {
    C64_BLACK       = 0,
    C64_WHITE       = 1,
    C64_RED         = 2,
    C64_CYAN        = 3,
    C64_PURPLE      = 4,
    C64_GREEN       = 5,
    C64_BLUE        = 6,
    C64_YELLOW      = 7,
    C64_ORANGE      = 8,
    C64_BROWN       = 9,
    C64_LIGHT_RED   = 10,
    C64_DARK_GRAY   = 11,
    C64_MEDIUM_GRAY = 12,
    C64_LIGHT_GREEN = 13,
    C64_LIGHT_BLUE  = 14,
    C64_LIGHT_GRAY  = 15,
} c64_color_t;

#endif /* C64KIT_COLORS_H */
