#include "common.h"
#include "dungeon/monster/ghosh.h"

/* End a waiting step of the U-Boat in Ghosh's scene: clear its timer and move on to the next step. */
void advance_ghosh_script_step(void) {
    ActorRecord *actor;

    actor = NODE_BODY(ghosh_scripted_actor);
    actor->action_timer = 0;
    actor->action_id++;
}
