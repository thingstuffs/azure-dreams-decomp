#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/monster/pulunpa.h"
#include "shared/actor_action_flags.h"

/* Checks an object action, dispatches its update, and clears flags as needed. */
s32 select_pulunpa_action(ActorRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 action_override) {
    ActorRecord *saved_object = object;
    s16 action_result;
    s32 override_bits;

    action_result = relink_entity_and_clear_high_flag(position, sprite, saved_object, 3, 6,
                           &saved_object->route_room);
    if (action_result < 0) {
        return 0;
    }
    override_bits = action_override << 16;
    if (override_bits == 0) {
        switch (action_result) {
        case 0:
            saved_object->action_id = 0xE;
            update_actor_status_and_mp(saved_object);
            return 0;
        case 2:
            choose_heading_and_advance_actor(saved_object, position, sprite, saved_object);
            return 0;
        }
    } else {
        choose_heading_and_advance_actor(saved_object, position, sprite, saved_object);
        return 0;
    }
    saved_object->movement_queue_state &= 0x7F;
    if (g_dungeon_status.flags & 8) {
        saved_object->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return 0;
    }
    return 1;
}

