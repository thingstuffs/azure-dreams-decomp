#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"

/* Probe for an eligible actor at the directional neighbor and current height. */
ActorRecord *probe_directional_neighbor(ActorRecord *entity, s32 x, s32 y, u32 direction) {
    ActorRecord *actor = entity;
    s32 direction_bits;
    s32 direction_offset;

    direction_bits = direction >> 8;
    direction_offset = direction_bits & 0xE;
    return find_eligible_actor_at_tile_and_height(
        actor,
        ((u16)dir_step_x[direction_offset >> 1] + x) & 0xFFFF,
        ((u16)dir_step_y[direction_offset >> 1] + y) & 0xFFFF,
        actor->ground_height);
}
