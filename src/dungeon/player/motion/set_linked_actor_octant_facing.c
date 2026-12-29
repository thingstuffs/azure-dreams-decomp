#include "dungeon/player.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/player/motion.h"
#include "shared/direction.h"

/* Set the indexed familiar's facing to 512 angle units per octant. */
void set_linked_actor_octant_facing(s32 index, s32 octant) {

    dungeon_player_actor->actor.tail.player.familiars[(s16)index]->creature.facing = (octant << DIRECTION_SHIFT);
}
