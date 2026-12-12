#include "common.h"
#include "dungeon/monster/ghosh.h"

/* The command handler clears this flag when the stream ends. */
s32 is_boss_record_empty(void) {
    ActorRecord *boss = NODE_BODY(ghosh_boss_node);

    return (u16)GHOSH_COMMAND_ACTIVE(boss) == 0;
}
