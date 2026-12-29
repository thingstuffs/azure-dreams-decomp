#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/entity.h"
#include "dungeon/item/position.h"
#include "dungeon/actor/position.h"




/* Try to create Salaman on the player's tile at ground height. Return 1 after clearing its sprite color and
 * initialising its stats, or 0 if creation failed. */
s32 spawn_salaman_on_player_tile(void) {
    s32 created;
    ActorRecord *entry;

    entry = create_salaman_at_tile(
        reference_tile_object.tile_x,
        reference_tile_object.tile_y,
        dungeon_player_actor->actor.creature.ground_height);
    if (entry != 0) {
        NODE_HEADER(entry)->sprite->color.word = 0;
        init_monster_from_stats(entry, entry->creature.species);
        created = 1;
    } else {
        created = 0;
    }
    return created;
}
