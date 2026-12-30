#include "dungeon/actor/effect.h"
#include "dungeon/monster/blume.h"

void update_blume_fade_in(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    if (update_actor_fade_in(actor, position, sprite)) {
        actor->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
