#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"

/* Select update_actor_turn_with_hp_decay after the countdown completes and the actor check succeeds. */
void install_actor_action_handler(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && (check_actor_floor_trap(sprite, actor) > 0)) {
        body->action_callback.handler = update_actor_turn_with_hp_decay;
    }
}
