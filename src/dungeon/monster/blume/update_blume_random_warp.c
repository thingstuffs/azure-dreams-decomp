#include "dungeon/actor/effect.h"
#include "dungeon/monster/blume.h"
#include "dungeon/actor.h"

void update_blume_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
