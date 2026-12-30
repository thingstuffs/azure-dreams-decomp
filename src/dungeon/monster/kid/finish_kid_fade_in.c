#include "dungeon/actor/effect.h"
#include "dungeon/monster/kid.h"

void update_kid_fade_in(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    if (update_actor_fade_in(actor, position, sprite)) {
        actor->action_callback.handler = update_kid_turn;
    }
}
