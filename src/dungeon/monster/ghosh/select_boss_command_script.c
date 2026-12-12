#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Select a table entry, reset its counter, and set the object flag. */
void select_boss_command_script(s32 table_index) {
    ActorRecord *boss;

    ghosh_command_ticks = 0;
    ghosh_command_stream = ghosh_boss_command_scripts[table_index];
    boss = NODE_BODY(ghosh_boss_node);
    GHOSH_COMMAND_ACTIVE(boss) = 1;
}
