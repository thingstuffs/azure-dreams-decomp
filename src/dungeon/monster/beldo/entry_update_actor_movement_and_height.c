#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo.h"

/* vector; owner-unresolved. */
void (*const D_80170804[1])(ActorRecord *, ObjectPosition *, SpriteFrameState *) __attribute__((aligned(4))) = {
    update_actor_movement_and_height
};
