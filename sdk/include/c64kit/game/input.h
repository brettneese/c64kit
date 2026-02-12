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

/* ── C64 Keyboard Matrix Defines ────────────────────────────────
 *
 * Each key is identified by a row (0-7) and a column bitmask.
 * Use with input_key_pressed(row, mask) or input_get_joy_or_keys().
 *
 * C64 keyboard matrix layout:
 *   Row 0: DEL, RET, CRSR-R, F7, F1, F3, F5, CRSR-D
 *   Row 1: 3, W, A, 4, Z, S, E, LSHIFT
 *   Row 2: 5, R, D, 6, C, F, T, X
 *   Row 3: 7, Y, G, 8, B, H, U, V
 *   Row 4: 9, I, J, 0, M, K, O, N
 *   Row 5: +, P, L, -, ., :, @, ,
 *   Row 6: POUND, *, ;, HOME, RSHIFT, =, ^, /
 *   Row 7: 1, <-, CTRL, 2, SPACE, C=, Q, RUNSTOP
 */

/* WASD movement keys */
#define KEY_W_ROW       1
#define KEY_W_MASK      0x02u
#define KEY_A_ROW       1
#define KEY_A_MASK      0x04u
#define KEY_S_ROW       1
#define KEY_S_MASK      0x20u
#define KEY_D_ROW       2
#define KEY_D_MASK      0x04u

/* Common action keys */
#define KEY_SPACE_ROW   7
#define KEY_SPACE_MASK  0x10u
#define KEY_RETURN_ROW  0
#define KEY_RETURN_MASK 0x02u
#define KEY_LSHIFT_ROW  1
#define KEY_LSHIFT_MASK 0x80u
#define KEY_RSHIFT_ROW  6
#define KEY_RSHIFT_MASK 0x10u

/* Number keys */
#define KEY_1_ROW       7
#define KEY_1_MASK      0x01u
#define KEY_2_ROW       7
#define KEY_2_MASK      0x08u
#define KEY_3_ROW       1
#define KEY_3_MASK      0x01u
#define KEY_4_ROW       1
#define KEY_4_MASK      0x08u
#define KEY_5_ROW       2
#define KEY_5_MASK      0x01u
#define KEY_6_ROW       2
#define KEY_6_MASK      0x08u
#define KEY_7_ROW       3
#define KEY_7_MASK      0x01u
#define KEY_8_ROW       3
#define KEY_8_MASK      0x08u
#define KEY_9_ROW       4
#define KEY_9_MASK      0x01u
#define KEY_0_ROW       4
#define KEY_0_MASK      0x08u

/* Function keys */
#define KEY_F1_ROW      0
#define KEY_F1_MASK     0x10u
#define KEY_F3_ROW      0
#define KEY_F3_MASK     0x20u
#define KEY_F5_ROW      0
#define KEY_F5_MASK     0x40u
#define KEY_F7_ROW      0
#define KEY_F7_MASK     0x08u

/* Arrow / cursor keys */
#define KEY_CRSR_DOWN_ROW   0
#define KEY_CRSR_DOWN_MASK  0x80u
#define KEY_CRSR_RIGHT_ROW  0
#define KEY_CRSR_RIGHT_MASK 0x04u

/* Other useful keys */
#define KEY_Q_ROW       7
#define KEY_Q_MASK      0x40u
#define KEY_E_ROW       1
#define KEY_E_MASK      0x40u
#define KEY_Z_ROW       1
#define KEY_Z_MASK      0x10u
#define KEY_X_ROW       2
#define KEY_X_MASK      0x80u
#define KEY_C_ROW       2
#define KEY_C_MASK      0x10u
#define KEY_U_ROW       3
#define KEY_U_MASK      0x40u
#define KEY_O_ROW       4
#define KEY_O_MASK      0x40u
#define KEY_RUNSTOP_ROW  7
#define KEY_RUNSTOP_MASK 0x80u

/** Initialize input scanning state. */
void input_init(void);

/** Poll joystick and keyboard state once. */
void input_poll(void);

/**
 * Get the most recent joystick state snapshot for the selected port.
 *
 * WARNING: CIA1 port A is shared between joystick port 2 and keyboard
 * row selection. If you also read the keyboard (input_key_pressed),
 * pressed keys can ghost through to the joystick reading -- e.g. 'W'
 * at row 1 may appear as joy2 "down", canceling the intended "up".
 *
 * For games that accept both joystick and keyboard, use
 * input_get_joy_or_keys() instead to avoid this ghosting.
 */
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

/**
 * Unified keyboard-or-joystick input that avoids CIA1 ghosting.
 *
 * Checks the 5 specified key positions (up/down/left/right/fire).
 * If any mapped key is pressed, builds the returned joy_state_t from
 * keyboard state only. Otherwise returns input_get_joy(port).
 *
 * Each key is specified as a (row, column_mask) pair.
 *
 * Example (WASD + space on port 2):
 *   input_get_joy_or_keys(JOY_PORT2,
 *       KEY_W_ROW, KEY_W_MASK,       // up
 *       KEY_S_ROW, KEY_S_MASK,       // down
 *       KEY_A_ROW, KEY_A_MASK,       // left
 *       KEY_D_ROW, KEY_D_MASK,       // right
 *       KEY_SPACE_ROW, KEY_SPACE_MASK // fire
 *   );
 */
joy_state_t input_get_joy_or_keys(
    joy_port_t port,
    uint8_t up_row, uint8_t up_mask,
    uint8_t down_row, uint8_t down_mask,
    uint8_t left_row, uint8_t left_mask,
    uint8_t right_row, uint8_t right_mask,
    uint8_t fire_row, uint8_t fire_mask
);

#endif /* C64KIT_GAME_INPUT_H */
