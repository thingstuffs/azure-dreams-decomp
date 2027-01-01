#include "common.h"
#include "dungeon/monster/ghosh.h"

/* If Ghosh exists, enable its script and turn choices and restart the default action script. */
void init_ghosh_script_state(void) {
    ObjectNodeHeader *node = ghosh_actor_node;

    if (node != NULL) {
        ActorRecord *actor = NODE_BODY(node);

        actor->tail.scratch.ghosh.script_active = GHOSH_SCRIPT_ACTIVE;
        actor->tail.scratch.ghosh.turn_choice_enabled = 1;
        ghosh_script_cursor = ghosh_default_action_script;
        ghosh_script_repeat_count = 0;
    }
}
