#include "dungeon/monster/golem.h"
#include "shared/actor_property_flags.h"


/* If the Golem's charge_state is set, clears it and ACTOR_CHARGED and returns 1; else returns 0. */
s32 consume_golem_charge(ActorRecord *body, ActorRecord *flag_actor) {
    if (body->tail.scratch.golem.charge_state) {
        body->tail.scratch.golem.charge_state = GOLEM_PUNCH_UNCHARGED;

        flag_actor->creature.property_flags &= ~ACTOR_CHARGED;
        return 1;
    }
    return 0;
}
