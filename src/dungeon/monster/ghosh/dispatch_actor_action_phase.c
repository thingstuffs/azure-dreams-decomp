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
s16 resolve_ghosh_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move)
{
    ActorRecord *base = actor;
    s16 action_state;
    s32 action_id;
    s32 result;

    if (base->tail.scratch.ghosh.relink_enabled != 0) {
        action_state = choose_creature_action_unless_blocked(position, sprite, base, NOTICE_RANGE_TILES, FORGET_RANGE_TILES,
                              &base->route_room);
        if (action_state < 0) {
            return 0;
        }
        if ((s16)force_move != 0) {
            advance_actor_path(base, position, sprite, base);
            return 0;
        }
    } else {
        action_state = 0;
    }

    switch (action_state) {
    case TURN_CHOICE_WAIT:
        action_id = ACTOR_STATE_NO_OP;
        actor->action_id = action_id;
        update_actor_status_and_mp(base);
        return 0;

    case TURN_CHOICE_MOVE:
        advance_actor_path(actor, position, sprite, base);
        return 0;

    case TURN_CHOICE_ACT:
        base->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(base) != 0) {
            result = 0;
            base->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return result;
        }
                        /* fall through */

    default:
        base->creature.movement_queue_state &= PATH_LENGTH_MASK;
        result = 1;
        if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
            return result;
        }
        result = 0;
        base->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return result;
    }
}
