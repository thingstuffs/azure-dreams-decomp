#include "dungeon/actor/effect.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor.h"

void resume_kid_behavior_after_spinning_fall(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    if (update_spinning_actor_fall(actor, motion, sprite, entity)) {
        actor->action_callback.handler = update_kid_behavior;
    }
}
