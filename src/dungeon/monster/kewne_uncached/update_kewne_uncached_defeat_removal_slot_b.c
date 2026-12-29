#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne_uncached.h"

/* Pass the actor on to the shared defeat and removal routine and return its result. */
s32 update_kewne_uncached_defeat_removal_slot_b(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_data) {
    return update_actor_defeat_removal(body, position, sprite, entity_data);
}
