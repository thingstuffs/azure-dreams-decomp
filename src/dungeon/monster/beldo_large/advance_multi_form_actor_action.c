#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/entity.h"


/* Move Beldo on to its next action, with the action phase and timer cleared. */
void advance_multi_form_actor_action(void) {
    ActorRecord *actor;

    actor = NODE_BODY(beldo_actor_node);
    actor->action_phase = 0;
    actor->action_timer = 0;
    actor->action_id++;
}
