#include "dungeon/player.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/player/motion.h"
#include "shared/direction.h"

/* Store the value scaled by 512 in the indexed object's field. */
void set_linked_actor_octant_facing(s32 index, s32 octant) {

    dungeon_player_actor->tail.player.familiars[(s16)index]->creature.facing = (octant << DIRECTION_SHIFT);
}
