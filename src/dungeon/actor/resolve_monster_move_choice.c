#include "dungeon/monster/hikewne.h"
#include "dungeon/actor.h"
#include "dungeon/player/object/action_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* func_80171854 keeps its address: bank_9bf000 places the Hikewne direction
 * selector there, but bank_10a3000 rebinds this address into a Grineut helper. */

/* Ask the move selector for an action; force or retry a stored move, rest, or finish the turn. */
s16 resolve_monster_move_choice(ActorRecord *initial, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    ActorRecord *actor;
    s16 action;
    s32 result;

    actor = initial;
    action = relink_entity_and_clear_high_flag(position, sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &actor->route_room);
    if (action < 0) {
        return 0;
    }
    if ((s16)force_move != 0) {
        func_80171854(actor, position, sprite, actor);
        return 0;
    }
    switch (action) {
    case TURN_CHOICE_WAIT:
        actor->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(actor);
        return 0;
    case TURN_CHOICE_MOVE:
        func_80171854(actor, position, sprite, actor);
        return 0;
    case TURN_CHOICE_ACT:
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(actor) != 0) {
            result = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return result;
        }
        break;
    }
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    result = 1;
    if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return result;
    }
    result = 0;
    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}
