#include "shared/object_node_flags.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"

/* Removes the active Beldo entity: detaches its record, updates the map cell flags at its tile,
 * unlinks its node and marks it for removal, then clears the slot. */
void remove_scene_actor(void) {
    ObjectNodeHeader **active_slot;
    ObjectNodeHeader *active_obj;

    active_slot = &beldo_active_entity;
    active_obj = *active_slot;
    if (active_obj != NULL) {
        ActorRecord *actor = NODE_BODY(active_obj);
        SpriteFrameState *sprite = active_obj->sprite;
        s32 tile_x;
        s32 tile_y;
        s32 tile_mask;

        detach_record_and_update_slot_state(actor);
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        unlink_entity_node(actor);
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        *active_slot = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
