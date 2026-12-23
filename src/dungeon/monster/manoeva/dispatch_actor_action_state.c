#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/manoeva.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Updates body state and flags according to the state handler result. */
s32 dispatch_actor_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_force_state) {
    ActorRecord *saved_actor;
    s32 call_result;
    s32 state;

    saved_actor = body;
    call_result = relink_entity_and_clear_high_flag(position, sprite, saved_actor, 2, 4, &saved_actor->route_room);
    call_result <<= 16;
    state = call_result >> 16;
    call_result = 0;
    if (state >= 0) {
        switch (state) {
        case 0:
            saved_actor->action_id = ACTOR_STATE_NO_OP;
            update_actor_status_and_mp(saved_actor);
            return 0;
        case 2:
            advance_actor_turn_path(saved_actor, position, sprite, saved_actor);
            return 0;
        case 1:
            saved_actor->movement_queue_state =
                    saved_actor->movement_queue_state & PATH_LENGTH_MASK;
            if (has_pending_dungeon_activity(saved_actor) != 0) {
                saved_actor->action_flags =
                    (saved_actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
                return 0;
            }
        /* fallthrough */
        default:
            saved_actor->movement_queue_state =
                    saved_actor->movement_queue_state & PATH_LENGTH_MASK;
            if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
                call_result = 1;
                break;
            }
            saved_actor->action_flags =
                (saved_actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
            return 0;
        }
    }
    return call_result;
}
