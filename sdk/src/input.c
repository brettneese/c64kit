/**
 * c64kit - Input implementation
 */
#include <c64kit/game/input.h>

static joy_state_t g_joy_port1 = {0};
static joy_state_t g_joy_port2 = {0};
static uint8_t g_keyboard_rows[8] = {0};

static joy_state_t input_decode_joy(uint8_t raw) {
    joy_state_t state;

    state.up = (raw & 0x01u) == 0;
    state.down = (raw & 0x02u) == 0;
    state.left = (raw & 0x04u) == 0;
    state.right = (raw & 0x08u) == 0;
    state.fire = (raw & 0x10u) == 0;
    state.raw = raw;

    return state;
}

void input_init(void) {
    input_poll();
}

void input_poll(void) {
    uint8_t saved_pra = CIA1.pra;
    uint8_t saved_prb = CIA1.prb;
    uint8_t saved_ddra = CIA1.ddra;
    uint8_t saved_ddrb = CIA1.ddrb;

    /* Joystick port 1 is read from CIA1 port B with port A driving low. */
    CIA1.ddra = 0xFF;
    CIA1.pra = 0x00;
    CIA1.ddrb = 0x00;
    g_joy_port1 = input_decode_joy(CIA1.prb);

    /* Joystick port 2 is read from CIA1 port A with port B driving low. */
    CIA1.ddrb = 0xFF;
    CIA1.prb = 0x00;
    CIA1.ddra = 0x00;
    g_joy_port2 = input_decode_joy(CIA1.pra);

    /* Keyboard matrix: drive one row low on port A, read columns on port B. */
    CIA1.ddra = 0xFF;
    CIA1.ddrb = 0x00;
    for (uint8_t row = 0; row < 8; ++row) {
        CIA1.pra = (uint8_t)~(1u << row);
        g_keyboard_rows[row] = (uint8_t)~CIA1.prb;
    }

    CIA1.pra = saved_pra;
    CIA1.prb = saved_prb;
    CIA1.ddra = saved_ddra;
    CIA1.ddrb = saved_ddrb;
}

joy_state_t input_get_joy(joy_port_t port) {
    if (port == JOY_PORT2) {
        return g_joy_port2;
    }
    return g_joy_port1;
}

uint8_t input_get_key_row(uint8_t row) {
    if (row > 7) {
        return 0;
    }
    return g_keyboard_rows[row];
}

bool input_key_pressed(uint8_t row, uint8_t column_mask) {
    return (input_get_key_row(row) & column_mask) != 0;
}
