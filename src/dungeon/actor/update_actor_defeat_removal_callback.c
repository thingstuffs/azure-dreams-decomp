#include "common.h"
#include "dungeon/actor.h"

/* Call update_actor_defeat_removal and discard its completion result. */
void update_actor_defeat_removal_callback(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    update_actor_defeat_removal(body, motion, sprite, actor);
}
