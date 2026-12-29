#include "dungeon/actor/effect.h"
#include "dungeon/monster/blume.h"

void finish_blume_fade_in(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    if (update_actor_fade_in(actor, motion, sprite)) {
        actor->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
