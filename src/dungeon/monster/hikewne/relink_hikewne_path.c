#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/hikewne.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Update entity state and flags according to the state query result. */
s16 relink_hikewne_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    state_type = (s16)relink_entity_and_clear_high_flag(position, secondary_context, entity, 3, 6, &entity->route_room);
    if (state_type < 0) return 0;
    if ((s16)force_move != 0) {
        choose_hikewne_move(entity, position, secondary_context, entity);
        result = 0;
        return result;
    }
    switch (state_type) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_hikewne_move(entity, position, secondary_context, entity);
        result = 0;
        return result;
    case TURN_CHOICE_ACT:
        entity->movement_queue_state &= 0x7F;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state &= 0x7F;
        if ((g_dungeon_status.flags & 8) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}
