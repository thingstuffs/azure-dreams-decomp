#include "shared/entity.h"
/* Dispatch the actor's turn and advance queued steps during movement. */
#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
static void advance_actor_along_path_points(ActorRecord *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite, ActorRecord *actor);
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "dungeon/item.h"
#include "dungeon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"
/* Routes actor updates through path movement, defeat or level checks, and pending action selection. */
void update_salaman_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_along_path_points(body, position, sprite, actor);
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        body->action_id = ACTOR_STATE_NO_OP;
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        if (actor->creature.hp == 0 || (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) != 0) {
            begin_salaman_defeat(body, position, sprite);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            if ((g_dungeon_status.active_actor == actor) &&
                ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) &&
                !(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
                actor->creature.experience = 0;
                g_dungeon_status.active_actor = NULL;
            }
            return;
        }
    }
    sprite->room_index = find_active_room_at_tile(
        sprite->tile_x, sprite->tile_y);
    if ((actor->creature.pending_turn_updates > 0) &&
        (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) ||
         (move_actor_after_in_turn_order(actor,
                                         NODE_BODY(primary_actor_record->creature.previous_actor_header)) == 0))) {
        choose_target_and_attack_or_step(body, position, sprite);
    }
}

/* Advances to the next stored path tile, updates facing, and sets the movement animation duration. */
static void advance_actor_along_path_points(ActorRecord *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite, ActorRecord *actor) {
    s32 step_count;
    s32 old_x;
    s32 old_y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    actor->creature.facing =
        get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                                             sprite->tile_y, &body->action_state_flags);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = NULL;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
