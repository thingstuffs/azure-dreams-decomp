#include "shared/dungeon_floor.h"
#include "dungeon/level/floor_flags.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/record_ptrs.h"
#include "dungeon/item/state.h"
#include "dungeon/data.h"
/* check_floor_collapse_limits tests the turn and action log counters. */
enum FloorCollapseLimit {
    FLOOR_COLLAPSE_TURN_LIMIT = 0x400, /* A higher player turn count triggers floor collapse */
    FLOOR_COLLAPSE_LOG_LIMIT = 0xC00, /* A higher action log write index triggers floor collapse */
};

/* With FLOOR_NO_SPAWNS clear, set FLOOR_COLLAPSE_TRIGGERED once when either counter exceeds its limit. */
s16 check_floor_collapse_limits(void) {
    if (!(dungeon_floor_flags & FLOOR_NO_SPAWNS) &&
        (dungeon_player_actor->floor_turns > FLOOR_COLLAPSE_TURN_LIMIT ||
         GAME_STATE->log.head.write_index > FLOOR_COLLAPSE_LOG_LIMIT) &&
        !(dungeon_floor_flags & FLOOR_COLLAPSE_TRIGGERED)) {
        dungeon_floor_flags |= FLOOR_COLLAPSE_TRIGGERED;
        return 1;
    }
    return 0;
}
