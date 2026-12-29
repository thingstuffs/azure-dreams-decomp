#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



/* Gives the multi-form actor a new action_id and restarts its action phase and timer. */
void set_multi_form_actor_action(s32 state_id) {
    ActorRecord *actor;

    actor = NODE_BODY(beldo_actor_node);
    actor->action_id = state_id;
    actor->action_phase = 0;
    actor->action_timer = 0;
}
