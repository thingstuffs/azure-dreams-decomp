#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"

/* Runs the actor hop-and-grow step and installs update_manoeva_item_disguise_and_fade when it completes. */
void advance_actor_hop_and_dispatch(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = update_manoeva_item_disguise_and_fade;
    }
}
