#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/state.h"



/* Set the state pointer to dispatch_target_action when update_linked_actor_motion succeeds. */
void advance_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor) != 0) {
        body->action_callback.handler = dispatch_target_action;
    }
}
