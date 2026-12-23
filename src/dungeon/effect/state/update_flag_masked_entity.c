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

/* actor_render_callbacks[5] receives the same actor in both body slots. */
/* Update an entity using source bytes and a flag-dependent mask, then set completion flags. */
void update_flag_masked_entity(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 update_mask;
    u8 tile_x;
    u8 tile_y;

    if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
        *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
    }
    detach_record_and_update_slot_state(entity);
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    update_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (entity->flags1C & ACTOR_PLAYER_SIDE) {
        update_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
    unlink_entity_node(entity);
    NODE_MARK_REMOVE(entity);
}
