/**
 * c64kit - Stack guard implementation
 */
#include <c64kit/game/stack_guard.h>
#include <c64kit/hw/vic.h>

static volatile uint8_t *const g_stack_canary = (volatile uint8_t *)0x0100;

#ifndef NDEBUG
static uint8_t g_flash_toggle = 0;
#endif

void stack_guard_init(void) {
    *g_stack_canary = STACK_GUARD_CANARY_VALUE;
}

bool stack_guard_check(void) {
    if (*g_stack_canary == STACK_GUARD_CANARY_VALUE) {
        return true;
    }

#ifndef NDEBUG
    g_flash_toggle ^= 1;
    if (g_flash_toggle) {
        vic_set_border_color(C64_RED);
    } else {
        vic_set_border_color(C64_BLACK);
    }
#endif

    return false;
}
