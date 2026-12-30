#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/garuda.h"

/* Forward all four effect callback arguments and the result. */
s32 remove_defeated_garuda(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    return update_actor_defeat_removal(body, position, sprite, actor);
}
