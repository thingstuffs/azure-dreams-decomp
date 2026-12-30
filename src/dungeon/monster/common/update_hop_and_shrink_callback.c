#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/state.h"

/* Forward both actor arguments, the position and the sprite to update_actor_hop_and_shrink and return its result. */
s32 update_monster_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    return update_actor_hop_and_shrink(body, position, sprite, actor);
}
