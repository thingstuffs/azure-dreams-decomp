#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state.h"

/* Returns whether the actor is on the ground; one that can hover then gets its hovering bit. */
s32 propagate_actor_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 flags = actor->flags1C;

    if (flags & ACTOR_GROUNDED) {
        if (actor->flags14 & ACTOR_CAN_HOVER) {
            actor->flags1C = flags | ACTOR_HOVERING;
        }
        return 1;
    }
    return 0;
}
