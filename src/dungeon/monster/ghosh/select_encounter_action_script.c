#include "common.h"
#include "dungeon/monster/ghosh.h"


/* Select a table entry, reset its counter, and mark the object state active. */
void select_encounter_action_script(s32 table_index) {
    ActorRecord *state;

    ghosh_script_repeat_count = 0;
    state = NODE_BODY(ghosh_actor_node);
    ghosh_script_cursor = ghosh_encounter_action_scripts[table_index];
    state->tail.scratch.ghosh.script_active = 1;
    state->tail.scratch.ghosh.script_index = table_index;
}
