#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"



/* Returns whether Ghosh's script_active is zero. */
s32 is_ghosh_script_inactive(void) {
    void *body = ghosh_actor_node + 1;
    ActorRecord *actor = body;

    return actor->tail.scratch.ghosh.script_active == GHOSH_SCRIPT_INACTIVE;
}
