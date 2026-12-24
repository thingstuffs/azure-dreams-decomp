#include "dungeon/actor/effect.h"
#include "dungeon/monster/blume.h"
#include "dungeon/actor.h"

void update_blume_random_warp(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    if (update_actor_random_warp(actor, motion, sprite, entity)) {
        actor->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
