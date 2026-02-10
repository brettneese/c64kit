/**
 * c64kit Bouncing Ball Demo
 *
 * Demonstrates game loop init/update/render separation with joystick input.
 */
#include <c64kit/c64kit.h>

static uint8_t ball_x = 20;
static uint8_t ball_y = 12;
static uint8_t prev_x = 20;
static uint8_t prev_y = 12;
static int8_t vel_x = 1;
static int8_t vel_y = 1;

static void game_init(void) {
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);
    text_clear_screen(32, C64_LIGHT_BLUE);

    text_put_string(6, 1, "C64KIT PHASE 2: GAME LOOP", C64_WHITE);
    text_put_string(5, 3, "JOYSTICK PORT 2 TO STEER", C64_YELLOW);
    text_put_string(6, 4, "FIRE TO REVERSE DIRECTION", C64_YELLOW);
    text_put_string(10, 23, "BOUNCING BALL DEMO", C64_LIGHT_GREEN);

    text_put_char(ball_x, ball_y, 'O', C64_WHITE);
}

static void game_update(uint16_t frame_counter) {
    joy_state_t joy = input_get_joy(JOY_PORT2);
    int16_t next_x;
    int16_t next_y;

    prev_x = ball_x;
    prev_y = ball_y;

    if (joy.left) {
        vel_x = -1;
    } else if (joy.right) {
        vel_x = 1;
    }

    if (joy.up) {
        vel_y = -1;
    } else if (joy.down) {
        vel_y = 1;
    }

    if (joy.fire) {
        vel_x = (int8_t)-vel_x;
        vel_y = (int8_t)-vel_y;
    }

    next_x = (int16_t)ball_x + vel_x;
    next_y = (int16_t)ball_y + vel_y;

    if (next_x < 0) {
        next_x = 0;
        vel_x = 1;
    } else if (next_x > 39) {
        next_x = 39;
        vel_x = -1;
    }

    if (next_y < 6) {
        next_y = 6;
        vel_y = 1;
    } else if (next_y > 22) {
        next_y = 22;
        vel_y = -1;
    }

    ball_x = (uint8_t)next_x;
    ball_y = (uint8_t)next_y;

    text_put_string(1, 0, "FRAME:", C64_CYAN);
    text_put_uint16(8, 0, frame_counter, C64_WHITE);
}

static void game_render(void) {
    text_put_char(prev_x, prev_y, ' ', C64_LIGHT_BLUE);
    text_put_char(ball_x, ball_y, 'O', C64_WHITE);
}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);

    return 0;
}
