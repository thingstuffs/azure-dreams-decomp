#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/entity.h"
#include "dungeon/item/position.h"
#include "dungeon/actor/position.h"




/* Creates an actor at the player's tile, clears its sprite colour and initializes its stats; returns whether one was made. */
s32 spawn_salaman_on_player_tile(void) {
    s32 found;
    ActorRecord *entry;

    entry = create_salaman_at_tile(
        reference_tile_object.tile_x,
        reference_tile_object.tile_y,
        dungeon_player_actor->creature.ground_height);
    if (entry != 0) {
        NODE_HEADER(entry)->sprite->color.word = 0;
        init_monster_from_stats(entry, entry->creature.species);
        found = 1;
    } else {
        found = 0;
    }
    return found;
}
