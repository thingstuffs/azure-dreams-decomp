#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/level/map_cell_flags.h"

/* The removal callback receives the same actor as its first and fourth arguments. */
/* Takes the actor off the floor: detaches it, frees its place on the tile, unlinks it and marks it for removal. */
void unlink_and_remove_actor(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 update_mask;
    u8 tile_x;
    u8 tile_y;

    if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
    }
    detach_record_and_update_slot_state(actor);
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    update_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        update_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
    unlink_entity_node(actor);
    NODE_MARK_REMOVE(actor);
}
