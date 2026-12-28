#include "dungeon/monster/golem.h"
#include "shared/actor_property_flags.h"


/* If the Golem's effect_state is set, clears it and ACTOR_CHARGED and returns 1; else returns 0. */
s32 consume_golem_charge(ActorRecord *body, ActorRecord *flag_actor) {
    if (body->tail.scratch.golem.action.parts.effect_state) {
        body->tail.scratch.golem.action.parts.effect_state = 0;

        flag_actor->creature.property_flags &= ~ACTOR_CHARGED;
        return 1;
    }
    return 0;
}
