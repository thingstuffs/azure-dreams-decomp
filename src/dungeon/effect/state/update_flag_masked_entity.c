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

/* actor_render_callbacks[5] receives the same actor in both body slots. */
/* Update an entity using source bytes and a flag-dependent mask, then set completion flags. */
void update_flag_masked_entity(ActorRecord *unused_0, ObjectPosition *unused_1, SpriteFrameState *source, ActorRecord *entity) {
    s32 update_mask;
    u8 source_24;
    u8 source_25;

    if ((g_dungeon_status.pending_display_owner) == NODE_HEADER(entity)) {
        *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
    }
    detach_record_and_update_slot_state(entity);
    source_24 = source->tile_x;
    source_25 = source->tile_y;
    update_mask = 0x3000;
    if (entity->flags1C & ACTOR_PLAYER_SIDE) {
        update_mask = 0x300;
    }
    update_map_cell_flags_with_item_limit(source_24, source_25, update_mask);
    unlink_entity_node((struct EntityLinkNode *)entity);
    NODE_HEADER(entity)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
