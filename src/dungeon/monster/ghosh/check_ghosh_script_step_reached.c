#include "common.h"
#include "dungeon/monster/ghosh.h"




/* Return whether the U-Boat has reached or passed the requested scene step. */
s32 check_ghosh_script_step_reached(s32 threshold) {
    void *body = ghosh_scripted_actor + 1;
    ActorRecord *actor = body;

    return actor->action_id >= threshold;
}
