#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Carries out Ghosh's choice to wait or move; returns 1 if it may act instead, else 0. */
s16 resolve_ghosh_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    ActorRecord *entity_data = actor;
    s16 action_state;
    s32 action_id;
    s32 may_act;

    if (entity_data->tail.scratch.ghosh.turn_choice_enabled != 0) {
        action_state = choose_creature_action_unless_blocked(position, sprite, entity_data, NOTICE_RANGE_TILES,
                                                             FORGET_RANGE_TILES, &entity_data->route_room);
        if (action_state < 0) {
            return 0;
        }
        if ((s16)force_move != 0) {
            choose_ghosh_move(entity_data, position, sprite, entity_data);
            return 0;
        }
    } else {
        action_state = TURN_CHOICE_WAIT;
    }

    switch (action_state) {
    case TURN_CHOICE_WAIT:
        action_id = ACTOR_STATE_NO_OP;
        actor->action_id = action_id;
        update_actor_status_and_mp(entity_data);
        return 0;

    case TURN_CHOICE_MOVE:
        choose_ghosh_move(actor, position, sprite, entity_data);
        return 0;

    case TURN_CHOICE_ACT:
        entity_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity_data) != 0) {
            may_act = 0;
            entity_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return may_act;
        }
                        /* fall through */

    default:
        entity_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        may_act = 1;
        if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
            return may_act;
        }
        may_act = 0;
        entity_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return may_act;
    }
}
