#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/entity.h"


/* Move Beldo on to its next action, with the action phase and timer cleared. */
void advance_multi_form_actor_action(void) {
    ActorRecord *state;

    state = NODE_BODY(beldo_actor_node);
    state->action_phase = 0;
    state->action_timer = 0;
    state->action_id++;
}
