#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/garuda.h"

/* Return 1 once the defeat sequence marks Garuda for removal, or 0 while it is still running. */
s32 remove_defeated_garuda(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    return update_actor_defeat_removal(body, position, sprite, actor);
}
