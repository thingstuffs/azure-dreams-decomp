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
void walk_salaman_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        advance_status_timers(actor);
        body->tail.scratch.salaman.cycles_left--;

        if ((body->tail.scratch.salaman.cycles_left <= 0 || (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) &&
            actor->creature.movement_queue_state == actor->creature.action_param) {
            begin_salaman_defeat(body, position, sprite);
            return;
        }
        body->action_callback.handler = update_salaman_turn;
    }

    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}

