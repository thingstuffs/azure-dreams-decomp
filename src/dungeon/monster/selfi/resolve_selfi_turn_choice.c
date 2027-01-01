#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/ghosh.h"

#include "dungeon/player/object/action_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Handles the turn choice of the Selfi in Ghosh's scene: it waits or moves and returns 0; returns 1 when the caller
 * should go on to act. */
s16 resolve_selfi_turn_choice(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s16 force_move) {
    ActorRecord *entity_data = body;
    s16 action_result;

    if (entity_data->tail.scratch.selfi.turn_choice_enabled != 0) {
        action_result = choose_creature_action_unless_blocked(position, sprite, entity_data, NOTICE_RANGE_TILES,
                                                              FORGET_RANGE_TILES, &entity_data->route_room);
        if (action_result < 0) {
            return 0;
        }
        if (force_move != 0) {
            choose_selfi_move(entity_data, position, sprite, entity_data);
            return 0;
        }
    } else {
        action_result = TURN_CHOICE_WAIT;
    }

    switch (action_result) {
    case TURN_CHOICE_WAIT:
        body->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity_data);
        return 0;

    case TURN_CHOICE_MOVE:
        choose_selfi_move(body, position, sprite, entity_data);
        return 0;

    case TURN_CHOICE_ACT:
        entity_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity_data) != 0) {
            entity_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return 0;
        }
                        /* fallthrough */
    default:
        entity_data->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
            return 1;
        }
        entity_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return 0;
    }
}
