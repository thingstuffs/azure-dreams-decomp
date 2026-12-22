#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"

/* Set the selected familiar's approach direction. */
void set_familiar_formation_offset(s32 entry_index, s8 approach_direction) {

    dungeon_actor_ring_anchor->tail.player.familiars[(s16)entry_index]->approach_direction = approach_direction;
}
