#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/system.h"


/*
 * Clears the floor and update flag bits, spawns the initial floor monsters and resets the timed
 * sequence data.
 */
void respawn_floor_monsters(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    dungeon_floor_flags = (s32)(dungeon_floor_flags & 0xEFFFFFFF);
    spawn_initial_floor_monsters();
    GAME_STATE->log.head.flags = (s16)(GAME_STATE->log.head.flags & 0xFFF6);
    reset_timed_sequence_data();
}
