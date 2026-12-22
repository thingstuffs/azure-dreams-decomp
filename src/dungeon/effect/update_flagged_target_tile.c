#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"

/* actor_render_callbacks[8] receives the same actor in both body slots. */
/* Award experience for a flagged target, detach it, update its tile flags, then unlink it and flag it for removal. */
void update_flagged_target_tile(ActorRecord *unused_0, ObjectPosition *unused_1, SpriteFrameState *source, ActorRecord *target) {
    void *target_body;
    s32 update_mask;
    s32 target_flags;
    u8 tile_x;
    u8 tile_y;

    target_body = target;
    if (source->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(target_body)) {
            g_dungeon_status.pending_display_owner = ((s32)g_dungeon_status.pending_display_owner) & 0x7FFFFFFF;
        }
        distribute_experience_awards(target);
        detach_record_and_update_slot_state(target);
        target_flags = target->flags1C;
        tile_x = source->tile_x;
        tile_y = source->tile_y;
        update_mask = 0x3000;
        if (target_flags & ACTOR_PLAYER_SIDE) {
            update_mask = 0x300;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
        unlink_entity_node(target_body);
        (NODE_HEADER(target)->flags) = (u16) (NODE_HEADER(target)->flags | NODE_REMOVE);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
