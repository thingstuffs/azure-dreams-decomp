#include "common.h"
#include "dungeon/monster/ghosh.h"


/* Turn on Ghosh's script and relinking and start the default action script from the beginning, if Ghosh exists. */
void initialize_ghosh_script_state(void) {
    ObjectNodeHeader *node = ghosh_actor_node;

    if (node != 0) {
        ActorRecord *actor = NODE_BODY(node);

        actor->tail.scratch.ghosh.script_active = 1;
        actor->tail.scratch.ghosh.relink_enabled = 1;
        ghosh_script_cursor = ghosh_default_action_script;
        ghosh_script_repeat_count = 0;
    }
}
