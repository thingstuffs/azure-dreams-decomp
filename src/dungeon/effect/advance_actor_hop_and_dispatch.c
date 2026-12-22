#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"

/* Runs the actor hop-and-grow step and installs dispatch_target_action when it completes. */
void advance_actor_hop_and_dispatch(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_target_action;
    }
}
