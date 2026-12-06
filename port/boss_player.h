#ifndef PORT_BOSS_PLAYER_H
#define PORT_BOSS_PLAYER_H

#include <stdint.h>

#define BOSS_PLAYER_COUNT 7

/* Set active playable boss: 0 = Bruce Lee (normal), 1..7 = Boss 1..7. */
void        boss_player_set(int boss_id);
int         boss_player_get(void);
const char *boss_player_name(int boss_id);

/* Hooks called from gba_call() when boss_id != 0. Return 1 if handled. */
int boss_player_on_frame_tick(uint32_t player);
int boss_player_process_input(uint32_t player);
int boss_player_on_take_damage(uint32_t player, uint32_t hit_info, uint32_t *ret_out);

#endif
