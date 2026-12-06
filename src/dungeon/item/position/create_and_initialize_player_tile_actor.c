#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/entity.h"
#include "dungeon/item/position.h"

extern void *create_player_tile_actor_at_coordinates();



/* Creates an actor at the player's tile, clears its sprite colour and initializes its stats; returns whether one was made. */
s32 create_and_initialize_player_tile_actor(void) {
    s32 found;
    ActorRecord *entry;

    entry = create_player_tile_actor_at_coordinates(
        reference_tile_object.tile_position.parts.tile_x,
        reference_tile_object.tile_position.parts.tile_y,
        dungeon_actor_ring_anchor->ground_height);
    if (entry != 0) {
        NODE_HEADER(entry)->sprite->color.word = 0;
        init_monster_from_stats(entry, entry->species);
        found = 1;
    } else {
        found = 0;
    }
    return found;
}
