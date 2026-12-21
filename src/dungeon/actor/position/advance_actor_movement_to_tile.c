#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"


   /* entity in advance_actor_movement_to_tile */


/* Updates the actor and entity counter, then advances the entity or sets its callback. */
void advance_actor_movement_to_tile(ActorRecord *entity_ptr, ObjectPosition *input_arg_1, void *input_arg_2, ActorRecord *actor_ptr)
{
    ObjectPosition *update_arg_1 = input_arg_1;
    void *update_arg_2 = input_arg_2;
    ActorRecord *actor = actor_ptr;
    u16 remaining_count;

    if (update_actor_movement_to_tile(entity_ptr, update_arg_1, update_arg_2, actor) != 0) {
        advance_status_timers(actor);
        remaining_count = entity_ptr->tail.scratch.common.unk_B4.halves.high - 1;
        entity_ptr->tail.scratch.common.unk_B4.halves.high = remaining_count;

        if (((remaining_count << 16) <= 0 || ((GAME_STATE->log.head.flags) & 8)) &&
            actor->movement_queue_state == actor->unk_8A) {
            set_actor_action_state_eight(entity_ptr, update_arg_1, update_arg_2);
            return;
        }
        entity_ptr->unk_8C.handler = actor_motion_resume_address;
    }

    if (g_dungeon_status.flags & 0x80) {
        entity_ptr->height_offset.parts.high = -0x20;
    }
}

