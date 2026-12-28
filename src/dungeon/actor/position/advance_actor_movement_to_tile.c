#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "dungeon/actor/motion.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"
#include "shared/action_log_codes.h"
#include "dungeon.h"



/* Moves the actor to its tile and then runs its statuses. When its moves are used up, or in a scripted scene, it is
 * defeated at the end of its path; else it goes back to its behavior. */
void advance_actor_movement_to_tile(ActorRecord *entity_ptr, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_movement_to_tile(entity_ptr, position, sprite, actor) != 0) {
        advance_status_timers(actor);
        entity_ptr->tail.scratch.common.unk_B4.halves.high--;

        if ((entity_ptr->tail.scratch.common.unk_B4.halves.high <= 0 || (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) &&
            actor->creature.movement_queue_state == actor->creature.action_param) {
            begin_actor_defeat(entity_ptr, position, sprite);
            return;
        }
        entity_ptr->action_callback.handler = dispatch_actor_behavior_state;
    }

    if (g_dungeon_status.flags & TURN_FAST) {
        entity_ptr->height_offset.parts.high = HOVER_HEIGHT;
    }
}

