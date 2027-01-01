#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/monster/pulunpa.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* A blocked choice returns 0 before any override. Otherwise a nonzero low half of the override forces a move.
 * Return 0 after waiting or moving, or during a player step. Return 1 to continue with the chosen action. */
s16 resolve_pulunpa_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 action_override) {
    ActorRecord *saved_object = actor;
    s16 action_result;
    s16 move_override = action_override;

    action_result = choose_creature_action_unless_blocked(position, sprite, saved_object, NOTICE_RANGE_TILES,
                                                          FORGET_RANGE_TILES, &saved_object->route_room);
    if (action_result < 0) {
        return 0;
    }
    if (move_override == 0) {
        switch (action_result) {
        case TURN_CHOICE_WAIT:
            saved_object->action_id = ACTOR_STATE_NO_OP;
            update_actor_status_and_mp(saved_object);
            return 0;
        case TURN_CHOICE_MOVE:
            choose_pulunpa_move(saved_object, position, sprite, saved_object);
            return 0;
        }
    } else {
        choose_pulunpa_move(saved_object, position, sprite, saved_object);
        return 0;
    }
    saved_object->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
        saved_object->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return 0;
    }
    return 1;
}
