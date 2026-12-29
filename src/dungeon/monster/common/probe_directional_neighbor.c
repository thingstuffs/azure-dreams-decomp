#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "shared/direction.h"

/* Probe for an eligible actor at the directional neighbor and current height. */
ActorRecord *probe_directional_neighbor(ActorRecord *entity, s32 x, s32 y, u32 direction) {
    s32 direction_index;

    direction_index = FACING_DIRECTION(direction);
    return find_eligible_actor_at_tile_and_height(
        entity,
        ((u16)dir_step_x[direction_index] + x) & 0xFFFF,
        ((u16)dir_step_y[direction_index] + y) & 0xFFFF,
        entity->creature.ground_height);
}
