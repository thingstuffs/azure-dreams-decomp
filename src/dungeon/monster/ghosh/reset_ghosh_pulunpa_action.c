#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Clears the phase and timer of Pulunpa's action. */
void reset_ghosh_pulunpa_action(void)
{
    ActorRecord *actor = NODE_BODY(ghosh_pulunpa_node);

    actor->action_phase = 0;
    actor->action_timer = 0;
}
