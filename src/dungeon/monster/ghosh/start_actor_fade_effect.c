#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/item/effect.h"

/* Create the linked fade effect on Ghosh and start a countdown of 60. Return 1, or 0 if the effect cannot be
 * created. */
s32 start_actor_fade_effect(void) {
    ObjectNodeHeader *result;
    ObjectNodeHeader *source = ghosh_actor_node;
    ActorRecord *status;

    status = NODE_BODY(source);
    result = create_return_magic_ascent_effect(source);
    status->action_data.nodes[0] = result;
    if (result == 0) {
        return 0;
    }
    status->tail.scratch.ghosh.state = 1;
    status->tail.scratch.ghosh.countdown = 60;
    return 1;
}
