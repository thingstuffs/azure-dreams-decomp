#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/pulunpa.h"

/* Pass Pulunpa's defeat update to the shared actor removal routine and return its result. */
s32 update_pulunpa_defeat_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_data) {
    return update_actor_defeat_removal(body, position, sprite, entity_data);
}
