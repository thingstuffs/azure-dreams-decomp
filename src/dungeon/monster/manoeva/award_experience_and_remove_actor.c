#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"

/* actor_render_callbacks[8] receives the same actor in both body slots. */
/* The defeat of the item disguise: once its animation ends or it goes off screen, distribute experience and detach the
 * actor. Update its side's tile count, unlink it and mark it for removal. */
void remove_defeated_manoeva_item_disguise(ActorRecord *unused_body, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *target_body;
    s32 update_mask;
    s32 target_flags;
    u8 tile_x;
    u8 tile_y;

    target_body = actor;
    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(target_body)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_awards(actor);
        detach_record_and_update_slot_state(actor);
        target_flags = actor->creature.state_flags;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        update_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (target_flags & ACTOR_PLAYER_SIDE) {
            update_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
        unlink_entity_node(target_body);
        (NODE_HEADER(actor)->flags) = NODE_HEADER(actor)->flags | NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
