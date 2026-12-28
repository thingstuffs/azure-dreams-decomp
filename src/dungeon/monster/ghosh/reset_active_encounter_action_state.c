#include "common.h"
#include "dungeon/monster/ghosh.h"



/* Clears the action phase and action timer of the Ghosh actor. */
void reset_active_encounter_action_state(void) {
    ActorRecord *state;
    void *body;

    body = ghosh_actor_node + 1;
    state = body;
    state->action_phase = 0;
    state->action_timer = 0;
}
