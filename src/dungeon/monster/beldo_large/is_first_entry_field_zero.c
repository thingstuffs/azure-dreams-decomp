#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



/* Test the script flag that Beldo's interpreter clears when it reads command zero. */
s32 is_large_beldo_script_inactive(void) {
    ActorRecord *actor = NODE_BODY(beldo_actor_node);

    return actor->tail.scratch.beldo_large.script_active == 0;
}
