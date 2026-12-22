#include "common.h"
#include "dungeon/monster/beldo.h"

/* Returns zero without reading or changing state. */
s32 return_zero_beldo_hook(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor_data) { return 0; }
