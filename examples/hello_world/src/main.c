/**
 * c64kit Hello World
 *
 * Demonstrates basic SDK usage:
 * - Setting border and background colors
 * - Clearing the screen
 * - Writing text to screen RAM
 *
 * No raw address writes -- everything through typed c64kit API.
 */
#include <c64kit/c64kit.h>

int main(void) {
    /* Set border and background to blue */
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);

    /* Clear screen with spaces, light blue text */
    text_clear_screen(32, C64_LIGHT_BLUE);

    /* Title centered on screen (40 cols, "C64KIT HELLO WORLD" = 19 chars -> col 10) */
    text_put_string(10, 5, "C64KIT HELLO WORLD", C64_WHITE);

    /* Subtitle */
    text_put_string(7, 8, "LLM-FRIENDLY C64 DEVELOPMENT", C64_LIGHT_BLUE);

    /* Decorative line */
    for (uint8_t x = 5; x < 35; x++) {
        text_put_code(x, 10, 64, C64_CYAN); /* Horizontal line character */
    }

    /* Info text */
    text_put_string(4, 13, "NO MAGIC NUMBERS. NO RAW POKES.", C64_YELLOW);
    text_put_string(4, 15, "TYPED API FOR VIC-II, SID, CIA.", C64_YELLOW);
    text_put_string(4, 17, "COMPILED WITH LLVM-MOS.", C64_LIGHT_GREEN);

    /* Footer */
    text_put_string(11, 22, "POWERED BY C64KIT", C64_MEDIUM_GRAY);

    /* Loop forever */
    for (;;) {
    }

    return 0;
}
