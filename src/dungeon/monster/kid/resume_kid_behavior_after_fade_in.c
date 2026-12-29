#include "dungeon/actor/effect.h"
#include "dungeon/monster/kid.h"

void finish_kid_fade_in(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    if (update_actor_fade_in(actor, motion, sprite)) {
        actor->action_callback.handler = update_kid_behavior;
    }
}
