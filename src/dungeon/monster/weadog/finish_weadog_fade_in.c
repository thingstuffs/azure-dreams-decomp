#include "dungeon/monster/weadog.h"
#include "dungeon/monster/blume.h"
#include "dungeon/actor/effect.h"

/* Resume the action dispatcher when the actor's fade-in completes. */
void update_weadog_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *unused_actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = dispatch_monster_actions_with_special;
    }
}
