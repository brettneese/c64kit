/**
 * c64kit - Input API
 *
 * Typed joystick and keyboard matrix scanning utilities.
 */
#ifndef C64KIT_GAME_INPUT_H
#define C64KIT_GAME_INPUT_H

#include <stdbool.h>
#include <stdint.h>
#include "../hw/cia.h"

/** Initialize input scanning state. */
void input_init(void);

/** Poll joystick and keyboard state once. */
void input_poll(void);

/** Get the most recent joystick state snapshot for the selected port. */
joy_state_t input_get_joy(joy_port_t port);

/**
 * Get the cached keyboard matrix row state.
 *
 * Returned bits are active high in this API:
 * - bit = 1 means key pressed in that column
 * - bit = 0 means key released
 */
uint8_t input_get_key_row(uint8_t row);

/** Check if a key is pressed using matrix row + column mask. */
bool input_key_pressed(uint8_t row, uint8_t column_mask);

#endif /* C64KIT_GAME_INPUT_H */
