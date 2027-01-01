#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Start the chosen command script of the Selfi in Ghosh's scene from its start and mark a command as active. */
void select_selfi_command_script(s32 table_index) {
    ActorRecord *selfi;

    ghosh_command_ticks = 0;
    ghosh_command_stream = ghosh_boss_command_scripts[table_index];
    selfi = NODE_BODY(ghosh_boss_node);
    GHOSH_COMMAND_ACTIVE(selfi) = GHOSH_SCRIPT_ACTIVE;
}
