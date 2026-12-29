#include "common.h"
#include "dungeon/monster/ghosh.h"


/* Select one of Ghosh's encounter action scripts by index, start it from the beginning and mark a script as active. */
void select_encounter_action_script(s32 table_index) {
    ActorRecord *actor;

    ghosh_script_repeat_count = 0;
    actor = NODE_BODY(ghosh_actor_node);
    ghosh_script_cursor = ghosh_encounter_action_scripts[table_index];
    actor->tail.scratch.ghosh.script_active = GHOSH_SCRIPT_ACTIVE;
    actor->tail.scratch.ghosh.script_index = table_index;
}
