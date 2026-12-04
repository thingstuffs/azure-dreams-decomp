#include "common.h"
#include "dungeon/monster/ghosh.h"


/* Select a table entry, reset its counter, and mark the object state active. */
void select_encounter_action_script(s32 table_index) {
    ActorRecord *state;

    ghosh_script_repeat_count = 0;
    state = (ActorRecord *)NODE_BODY(ghosh_actor_node);
    ghosh_script_cursor = ghosh_encounter_action_scripts[table_index];
    state->unk_B0.parts.substep = 1;
    state->unk_AC.halves.low.s = table_index;
}
