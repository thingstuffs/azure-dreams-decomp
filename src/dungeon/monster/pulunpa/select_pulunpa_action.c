#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/monster/pulunpa.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Checks an object action, dispatches its update, and clears flags as needed. */
s16 select_pulunpa_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 action_override) {
    ActorRecord *saved_object = actor;
    s16 action_result;
    s32 override_bits;

    action_result = relink_entity_and_clear_high_flag(position, sprite, saved_object, NOTICE_RANGE_TILES, FORGET_RANGE_TILES,
                           &saved_object->route_room);
    if (action_result < 0) {
        return 0;
    }
    override_bits = action_override << 16;
    if (override_bits == 0) {
        switch (action_result) {
        case TURN_CHOICE_WAIT:
            saved_object->action_id = ACTOR_STATE_NO_OP;
            update_actor_status_and_mp(saved_object);
            return 0;
        case TURN_CHOICE_MOVE:
            choose_heading_and_advance_actor(saved_object, position, sprite, saved_object);
            return 0;
        }
    } else {
        choose_heading_and_advance_actor(saved_object, position, sprite, saved_object);
        return 0;
    }
    saved_object->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
        saved_object->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return 0;
    }
    return 1;
}

