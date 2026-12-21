#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/data.h"


/* Select a table entry, reset its counter, and record the active index in object state. */
void start_multi_form_action_script(s32 table_index) {
    ActorRecord *state;

    beldo_script_timer = 0;
    state = NODE_BODY(beldo_actor_nodes);
    encounter_script_cursor = multi_form_action_scripts[table_index];
    state->tail.scratch.beldo_large.script_active = 1;
    state->tail.scratch.beldo_large.script_index = table_index;
}
