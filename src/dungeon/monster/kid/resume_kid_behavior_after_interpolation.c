#include "dungeon/actor/motion.h"
#include "dungeon/monster/kid.h"

void settle_kid_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_kid_turn;
    }
}
