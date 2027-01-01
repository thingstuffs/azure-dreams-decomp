#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Set the U-Boat in Ghosh's scene back to its first step, with its timer cleared. */
void clear_ghosh_scripted_action(void) {
    ActorRecord *actor;

    actor = NODE_BODY(ghosh_scripted_actor);
    actor->action_id = GHOSH_SCENE_WAIT;
    actor->action_timer = 0;
}
