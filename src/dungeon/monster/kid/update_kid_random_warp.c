#include "dungeon/actor/effect.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor.h"

void update_kid_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_kid_turn;
    }
}
