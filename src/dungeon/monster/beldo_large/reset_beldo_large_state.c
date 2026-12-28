#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"

/* Clears the mode and timer in the Beldo script node data. */
void reset_scripted_kewne_action(void) {
    ActorRecord *state = NODE_BODY(beldo_script_node);
    state->action_id = 0; state->action_timer = 0;
}
