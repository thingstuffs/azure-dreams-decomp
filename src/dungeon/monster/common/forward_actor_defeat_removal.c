#include "common.h"
#include "dungeon/actor.h"

/* Forward the four actor arguments to update_actor_defeat_removal and return its result. */
s32 forward_actor_defeat_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    return update_actor_defeat_removal(body, position, sprite, actor);
}
