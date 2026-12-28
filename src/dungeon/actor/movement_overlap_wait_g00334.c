#include "shared/object_node_flags.h"
/* Tries to move the actor to a valid position and starts a wait on overlap. */
#include "dungeon/actor/movement_overlap_wait_g00334.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/actor.h"
#include "dungeon/level/tile.h"

/* Moves an actor off a tile that is taken: starts a slide to a free tile nearby, else a random warp. Returns 1 if
 * either started. */
s32 try_move_actor_to_valid_position(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 move_result;
    s16 old_x;
    s16 old_y;
    u32 entity_flags;
    u32 post_flags;
    u8 player_state;

    if ((has_pending_dungeon_activity(entity) == 0) &&
        ((NODE_HEADER(actor)->flags & NODE_REMOVE) == 0) &&
        ((entity->creature.state_flags & ACTOR_LIFTED) == 0) &&
        ((entity->creature.property_flags & ACTOR_MOTION_HELD) == 0) &&
        ((player_state = primary_actor_record->action_id) != PLAYER_STATE_PUSH) &&
        (player_state != ACTOR_STATE_ATTACK) &&
        (check_actor_targetable(entity) != 0)) {
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        move_result = move_actor_off_occupied_tile(sprite, entity);
        if (move_result != 0) {
            entity_flags = entity->creature.state_flags | ACTOR_REFRESH_GROUND;
            entity->creature.state_flags = entity_flags;
            update_map_cell_flags_with_item_limit(old_x, old_y, (entity_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
            post_flags = entity->creature.state_flags;
            set_tile_flags_or_count_occupant(sprite->tile_x,
                          sprite->tile_y,
                          (post_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

            if (move_result == 1) {
                begin_actor_settle(actor, position, sprite, entity);
                return 1;
            } else {
                begin_actor_random_warp(actor, position, sprite, entity);
                return 1;
            }
        }
    }
    return 0;
}

/* Sets the entity state to ACTOR_STATE_SETTLE, clears its progress, and increments the global counter. */
void begin_actor_settle(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
    entity->action_id = ACTOR_STATE_SETTLE;
    entity->action_phase = 0;
    entity->action_callback.handler = 0;
    entity->action_timer = 4;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
