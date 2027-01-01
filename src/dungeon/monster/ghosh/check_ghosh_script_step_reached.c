#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Return whether the U-Boat has reached or passed the requested scene step. */
s32 check_ghosh_script_step_reached(s32 threshold) {
    ActorRecord *actor = NODE_BODY(ghosh_scripted_actor);

    return actor->action_id >= threshold;
}
