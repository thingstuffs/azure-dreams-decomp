#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Reset the Pulunpa actor's current action. */
void reset_facing_sprite_state(void)
{
    ActorRecord *work = NODE_BODY(ghosh_pulunpa_node);

    work->action_phase = 0;
    work->action_timer = 0;
}
