#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



/* Sets Beldo back to action 0, with the action phase and timer cleared. */
void reset_multi_form_actor_action(void) {
    ActorRecord *actor;

    actor = NODE_BODY(beldo_actor_node);
    actor->action_id = 0;
    actor->action_phase = 0;
    actor->action_timer = 0;
}
