#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_idle_actor_turn when it returns
 * positive.
 */
void run_actor_floor_trap_check(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_idle_actor_turn;
    }
}
