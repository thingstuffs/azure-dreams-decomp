#include "dungeon/monster/golem.h"
#include "shared/actor_property_flags.h"


/* Requires and clears the object flag at 0xAE, then ends the charge. */
s32 consume_pending_flag(ActorRecord *body, ActorRecord *flag_actor) {
    if (body->tail.scratch.golem.action.parts.effect_state) {
        body->tail.scratch.golem.action.parts.effect_state = 0;

        flag_actor->flags14 &= ~ACTOR_CHARGED;
        return 1;
    }
    return 0;
}
