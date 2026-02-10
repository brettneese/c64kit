/**
 * c64kit - Stack Guard
 *
 * Lightweight runtime stack overflow detection.
 */
#ifndef C64KIT_GAME_STACK_GUARD_H
#define C64KIT_GAME_STACK_GUARD_H

#include <stdbool.h>
#include <stdint.h>

#define STACK_GUARD_CANARY_VALUE 0xA5

/** Write the canary to $0100. */
void stack_guard_init(void);

/**
 * Check whether the canary is intact.
 *
 * Returns true if stack canary is unchanged.
 */
bool stack_guard_check(void);

#endif /* C64KIT_GAME_STACK_GUARD_H */
