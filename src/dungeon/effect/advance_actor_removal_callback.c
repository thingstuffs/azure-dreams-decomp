#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"


void advance_actor_removal_callback(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    advance_actor_removal(body, motion, sprite, actor);
}
