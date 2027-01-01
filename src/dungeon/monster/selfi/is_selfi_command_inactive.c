#include "common.h"
#include "dungeon/monster/ghosh.h"

/* The command handler clears this flag when the stream ends. */
s32 is_selfi_command_inactive(void) {
    ActorRecord *selfi = NODE_BODY(ghosh_boss_node);

    return (u16)GHOSH_COMMAND_ACTIVE(selfi) == GHOSH_SCRIPT_INACTIVE;
}
