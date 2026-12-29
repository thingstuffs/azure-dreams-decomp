#include "common.h"
#include "dungeon/monster/ghosh.h"



/* Set the U-Boat in Ghosh's scene back to its first step, with its timer cleared. */
void clear_ghosh_scripted_action(void) {
    ActorRecord *actor;
    void *body;

    body = ghosh_scripted_actor + 1;
    actor = body;
    actor->action_id = 0;
    actor->action_timer = 0;
}
