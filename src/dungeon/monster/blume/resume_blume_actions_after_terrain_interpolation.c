#include "dungeon/actor/motion.h"
#include "dungeon/monster/blume.h"

void resume_blume_actions_after_terrain_interpolation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
