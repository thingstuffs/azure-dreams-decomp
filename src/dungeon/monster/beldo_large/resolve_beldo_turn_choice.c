#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Take Beldo's turn choice after its delay: wait or move here and return 0; return 1 when the chosen action is to go
 * ahead. */
s16 resolve_beldo_turn_choice(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    ActorRecord *actor = entity;
    s16 turn_choice;
    s32 action_id;
    s32 may_continue;
    u8 delay;

    delay = actor->tail.scratch.beldo_large.action_delay;
    turn_choice = TURN_CHOICE_WAIT;
    if (delay == 0) {
        turn_choice = choose_creature_action_unless_blocked(position, sprite, actor, NOTICE_RANGE_TILES,
                                                            FORGET_RANGE_TILES, &actor->route_room);
        if (turn_choice < 0) {
            return 0;
        }
        if ((s16)force_move != 0) {
            advance_actor_movement_step(actor, position, sprite, actor);
            return 0;
        }
    } else {
        actor->tail.scratch.beldo_large.action_delay = delay - 1;
    }

    switch (turn_choice) {
    case TURN_CHOICE_WAIT:
        action_id = ACTOR_STATE_NO_OP;
        entity->action_id = action_id;
        update_actor_status_and_mp(actor);
        return 0;
    case TURN_CHOICE_MOVE:
        advance_actor_movement_step(entity, position, sprite, actor);
        return 0;
    case TURN_CHOICE_ACT:
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(actor) != 0) {
            may_continue = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return may_continue;
        }
        break;
    }
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    may_continue = 1;
    if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return may_continue;
    }
    may_continue = 0;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return may_continue;
}
