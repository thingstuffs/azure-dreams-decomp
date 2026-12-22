#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "dungeon/monster/ghosh.h"



#include "dungeon/player/object/action_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates an entity's state and flags according to its action result. */
s32 update_boss_action_result(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s16 force_action) {
    ActorRecord *entity_data = body;
    s16 action_result;

    if (entity_data->tail.scratch.ghosh_boss.boss_active != 0) {
        action_result = relink_entity_and_clear_high_flag(position, sprite, entity_data, 3, 6, &entity_data->route_room);
        if (action_result < 0) {
            return 0;
        }
        if (force_action != 0) {
            advance_boss_actor_movement_state(entity_data, position, sprite, entity_data);
            return 0;
        }
    } else {
        action_result = 0;
    }

    switch (action_result) {
    case TURN_CHOICE_WAIT:
        body->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity_data);
        return 0;

    case TURN_CHOICE_MOVE:
        advance_boss_actor_movement_state(body, position, sprite, entity_data);
        return 0;

    case TURN_CHOICE_ACT:
        entity_data->movement_queue_state &= 0x7F;
        if ((s16)has_pending_dungeon_activity(entity_data) != 0) {
            entity_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return 0;
        }
                        /* fallthrough */
    default:
        entity_data->movement_queue_state &= 0x7F;
        if (!(g_dungeon_status.flags & 8)) {
            return 1;
        }
        entity_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return 0;
    }
}
