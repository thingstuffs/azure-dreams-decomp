#include "dungeon/actor.h"
#include "dungeon/monster/blume.h"

void resume_blume_actions_after_hop(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_hop_and_grow(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
