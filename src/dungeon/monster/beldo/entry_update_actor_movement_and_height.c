#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo.h"

void (*const beldo_slot_g_update_pointer[1])(ActorRecord *, ObjectPosition *, SpriteFrameState *) __attribute__((aligned(4))) = {
    update_actor_movement_and_height
};
