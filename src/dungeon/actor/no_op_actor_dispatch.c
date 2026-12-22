#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"

/* Returns without reading or changing state. */
void no_op_actor_dispatch(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *unused_sprite, ActorRecord *unused_actor)
{
}
