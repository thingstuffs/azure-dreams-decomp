#include "dungeon/actor/motion.h"
#include "dungeon/monster/kid.h"

void resume_kid_behavior_after_interpolation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor)) {
        body->action_callback.handler = update_kid_behavior;
    }
}
