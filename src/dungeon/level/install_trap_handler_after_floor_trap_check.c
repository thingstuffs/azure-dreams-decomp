#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_actor_facing_animation when it returns
 * positive.
 */
void install_trap_handler_after_floor_trap_check(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_actor_facing_animation;
    }
}
