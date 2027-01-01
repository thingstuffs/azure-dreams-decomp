#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"

/* Returns whether Ghosh's script_active is zero. */
s32 is_ghosh_script_inactive(void) {
    ActorRecord *actor = NODE_BODY(ghosh_actor_node);

    return actor->tail.scratch.ghosh.script_active == GHOSH_SCRIPT_INACTIVE;
}
