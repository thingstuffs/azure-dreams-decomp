#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/manoeva.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Carries out Manoeva's turn choice to wait or move and returns 0; returns 1 when the caller should go on to act. */
s32 dispatch_actor_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 unused_force_state) {
    ActorRecord *saved_actor;
    s32 choice_or_may_continue;
    s32 choice;

    saved_actor = body;
    choice_or_may_continue = choose_creature_action_unless_blocked(position, sprite, saved_actor, 2, 4, &saved_actor->route_room);
    choice_or_may_continue <<= 16;
    choice = choice_or_may_continue >> 16;
    choice_or_may_continue = 0;
    if (choice >= 0) {
        switch (choice) {
        case 0:
            saved_actor->action_id = ACTOR_STATE_NO_OP;
            update_actor_status_and_mp(saved_actor);
            return 0;
        case 2:
            advance_actor_turn_path(saved_actor, position, sprite, saved_actor);
            return 0;
        case 1:
            saved_actor->creature.movement_queue_state =
                    saved_actor->creature.movement_queue_state & PATH_LENGTH_MASK;
            if (has_pending_dungeon_activity(saved_actor) != 0) {
                saved_actor->creature.action_flags =
                    (saved_actor->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
                return 0;
            }
        /* fallthrough */
        default:
            saved_actor->creature.movement_queue_state =
                    saved_actor->creature.movement_queue_state & PATH_LENGTH_MASK;
            if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
                choice_or_may_continue = 1;
                break;
            }
            saved_actor->creature.action_flags =
                (saved_actor->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
            return 0;
        }
    }
    return choice_or_may_continue;
}
