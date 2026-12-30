#include "dungeon/actor/motion.h"
#include "dungeon/monster/blume.h"

void settle_blume_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
