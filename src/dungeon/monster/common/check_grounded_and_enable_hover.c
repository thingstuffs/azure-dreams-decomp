#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state.h"

/* Returns whether the actor is on the ground; one that can hover then gets its hovering bit. */
s32 check_grounded_and_enable_hover(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    s32 flags = actor->creature.state_flags;

    if (flags & ACTOR_GROUNDED) {
        if (actor->creature.property_flags & ACTOR_CAN_HOVER) {
            actor->creature.state_flags = flags | ACTOR_HOVERING;
        }
        return 1;
    }
    return 0;
}
