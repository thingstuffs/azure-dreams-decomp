#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* Resume idle turns when the actor is set down and no floor trap starts. */
void finish_actor_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) && check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_idle_actor_turn;
    }
}
