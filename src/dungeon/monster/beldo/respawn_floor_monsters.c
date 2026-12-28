#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/system.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"


/*
 * Allows monsters to appear again, spawns the floor's first ones, clears the scripted scene and playback flags and
 * points the action log back to its own entries.
 */
void respawn_floor_monsters(void) {
    dungeon_floor_flags &= ~FLOOR_NO_SPAWNS;
    spawn_initial_floor_monsters();
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
}
