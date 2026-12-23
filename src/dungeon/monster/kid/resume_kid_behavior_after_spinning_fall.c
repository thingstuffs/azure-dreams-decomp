#include "dungeon/actor/effect.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor.h"

void update_kid_random_warp(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    if (update_actor_random_warp(actor, motion, sprite, entity)) {
        actor->action_callback.handler = update_kid_behavior;
    }
}
