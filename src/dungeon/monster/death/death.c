#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/death.h"

/* Runs the shared actor defeat removal for Death and returns its result. */
s32 remove_defeated_death(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_data) {
    return update_actor_defeat_removal(body, position, sprite, entity_data);
}
