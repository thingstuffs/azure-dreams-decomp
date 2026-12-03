#include "common.h"
#include "dungeon/monster/ghosh.h"


/* Initialize the current object state and reset the default table counter. */
void initialize_ghosh_script_state(void) {
    ObjectNodeHeader *node = ghosh_actor_node;

    if (node != 0) {
        ActorRecord *state = NODE_BODY(node);

        state->unk_B0.parts.substep = 1;
        state->unk_AC.halves.high.s = 1;
        ghosh_script_cursor = ghosh_default_action_script;
        ghosh_script_repeat_count = 0;
    }
}
