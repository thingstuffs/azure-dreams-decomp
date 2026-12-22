#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"



/* Updates the actor and entity counter, then advances the entity or sets its callback. */
void advance_actor_movement_to_tile(ActorRecord *entity_ptr, ObjectPosition *position, void *input_arg_2, ActorRecord *actor)
{
    if (update_actor_movement_to_tile(entity_ptr, position, input_arg_2, actor) != 0) {
        advance_status_timers(actor);
        entity_ptr->tail.scratch.common.unk_B4.halves.high--;

        if (((s16)entity_ptr->tail.scratch.common.unk_B4.halves.high <= 0 || (GAME_STATE->log.head.flags & 8)) &&
            actor->movement_queue_state == actor->action_param) {
            set_actor_action_state_eight(entity_ptr, position, input_arg_2);
            return;
        }
        entity_ptr->action_callback.handler = actor_motion_resume_address;
    }

    if (g_dungeon_status.flags & 0x80) {
        entity_ptr->height_offset.parts.high = -0x20;
    }
}

