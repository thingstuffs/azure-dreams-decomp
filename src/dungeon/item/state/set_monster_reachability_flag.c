#include "shared/dungeon_floor.h"
#include "dungeon/level/floor_flags.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/state.h"
#include "dungeon/data.h"
/* Sets flag 0x400000 once when the blocking flag is clear and either threshold is met. */
s16 check_floor_collapse_limits(void) {
    if (!(dungeon_floor_flags & FLOOR_NO_SPAWNS)
        && (((PlayerRecord *)dungeon_player_actor)->floor_turns > 0x400 || GAME_STATE->log.head.write_index > 0xC00)
        && !(dungeon_floor_flags & 0x400000)) {
        dungeon_floor_flags |= 0x400000;
        return 1;
    }
    return 0;
}
