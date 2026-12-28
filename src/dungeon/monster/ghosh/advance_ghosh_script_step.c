#include "common.h"
#include "dungeon/monster/ghosh.h"



/* End a waiting step of the U-Boat in Ghosh's scene: clear its timer and move on to the next step. */
void advance_ghosh_script_step(void) {
    ActorRecord *object;
    void *body;

    body = ghosh_scripted_actor + 1;
    object = body;
    object->action_timer = 0;
    object->action_id++;
}
