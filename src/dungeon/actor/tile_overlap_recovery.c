#include "shared/object_node_flags.h"
#include "dungeon/actor/tile_overlap_recovery.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/actor.h"
#include "dungeon/level/tile.h"

/* Moves an actor off a tile that is taken: starts a slide to a free tile nearby, else a random warp. Returns 1 if
 * either started. */
s32 try_move_actor_to_valid_position(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                     ActorRecord *actor) {
    s32 move_result;
    s16 old_x;
    s16 old_y;
    u32 entity_flags;
    u32 post_flags;
    u8 player_state;

    if ((has_pending_dungeon_activity(actor) == 0) &&
        ((NODE_HEADER(body)->flags & NODE_REMOVE) == 0) &&
        ((actor->creature.state_flags & ACTOR_LIFTED) == 0) &&
        ((actor->creature.property_flags & ACTOR_MOTION_HELD) == 0) &&
        ((player_state = primary_actor_record->action_id) != PLAYER_STATE_PUSH) &&
        (player_state != ACTOR_STATE_ATTACK) &&
        (check_actor_targetable(actor) != 0)) {
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        move_result = move_actor_off_occupied_tile(sprite, actor);
        if (move_result != OVERLAP_NO_CHANGE) {
            entity_flags = actor->creature.state_flags | ACTOR_REFRESH_GROUND;
            actor->creature.state_flags = entity_flags;
            update_map_cell_flags_with_item_limit(old_x, old_y,
                                                  (entity_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                     : TILE_OTHER_SIDE_COUNT_MASK);
            post_flags = actor->creature.state_flags;
            set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                             (post_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                              : TILE_OTHER_SIDE_COUNT_MASK);

            if (move_result == OVERLAP_RELOCATED) {
                begin_actor_settle(body, position, sprite, actor);
                return 1;
            } else {
                begin_actor_random_warp(body, position, sprite, actor);
                return 1;
            }
        }
    }
    return 0;
}

/* Sets the entity state to ACTOR_STATE_SETTLE, clears its progress, and increments the global counter. */
void begin_actor_settle(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                        ActorRecord *unused_actor) {
    body->action_id = ACTOR_STATE_SETTLE;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    body->action_timer = 4;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
