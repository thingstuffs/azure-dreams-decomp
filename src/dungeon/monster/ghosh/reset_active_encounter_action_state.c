#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Clears the action phase and action timer of the Ghosh actor. */
void reset_active_encounter_action_state(void) {
    ActorRecord *actor;

    actor = NODE_BODY(ghosh_actor_node);
    actor->action_phase = 0;
    actor->action_timer = 0;
}
