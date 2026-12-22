#include "shared/object_node_flags.h"
/* Tries to move the actor to a valid position and starts a wait on overlap. */
#include "dungeon/actor/movement_overlap_wait_g00334.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor.h"

/* Try to move the entity, update positional sounds, and select the next action state. */
s32 try_move_actor_to_valid_position(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 move_result;
    s16 old_x;
    s16 old_y;
    u32 entity_flags;
    u32 post_flags;
    u8 player_state;

    if (((has_pending_dungeon_activity(entity) << 16) == 0) &&
        ((NODE_HEADER(actor)->flags & NODE_REMOVE) == 0) &&
        ((entity->flags1C & ACTOR_LIFTED) == 0) &&
        ((entity->flags14 & 0x100000) == 0) &&
        ((player_state = primary_actor_record->action_id) != 0x18) &&
        (player_state != 0x11) &&
        (check_entity_eligibility(entity) != 0)) {
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        move_result = (s16)update_object_coordinates_if_valid(sprite, entity);
        if (move_result != 0) {
            entity_flags = entity->flags1C | ACTOR_REFRESH_GROUND;
            entity->flags1C = entity_flags;
            update_map_cell_flags_with_item_limit(old_x, old_y, (entity_flags & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            post_flags = entity->flags1C;
            cycle_map_cell_flags(sprite->tile_x,
                          sprite->tile_y,
                          (post_flags & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            if (move_result == 1) {
                begin_actor_overlap_wait(actor, position, sprite, entity);
                return 1;
            } else {
                begin_actor_random_warp(actor, position, sprite, entity);
                return 1;
            }
        }
    }
    return 0;
}

/* Sets the entity state to 3, clears its progress, and increments the global counter. */
void begin_actor_overlap_wait(ActorRecord *entity, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *unused_3) {
    entity->action_id = 3;
    entity->action_phase = 0;
    entity->unk_8C.handler = 0;
    entity->action_timer = 4;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
