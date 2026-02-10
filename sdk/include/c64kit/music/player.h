/**
 * c64kit - SID music player wrapper
 */
#ifndef C64KIT_MUSIC_PLAYER_H
#define C64KIT_MUSIC_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t load_address;
    uint16_t init_address;
    uint16_t play_address;
    uint8_t song_count;
} music_player_config_t;

void music_player_init(const music_player_config_t *config);
bool music_player_start(uint8_t song_index);
void music_player_tick(void);
void music_player_pause(void);
void music_player_resume(void);
void music_player_stop(void);
bool music_player_is_playing(void);

#endif /* C64KIT_MUSIC_PLAYER_H */
