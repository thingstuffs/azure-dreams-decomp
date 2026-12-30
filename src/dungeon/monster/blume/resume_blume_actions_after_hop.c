#include "dungeon/actor.h"
#include "dungeon/monster/blume.h"

void update_blume_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
