#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/item/effect.h"

/* Store the object query result and set an active flag and countdown when nonzero. */
s32 start_actor_fade_effect(void) {
    void *result;
    ObjectNodeHeader *source = ghosh_actor_node;
    ActorRecord *status;

    status = NODE_BODY(source);
    result = create_linked_actor_fade_effect(source);
    status->action_data.address = result;
    if (result == 0) {
        return 0;
    }
    status->tail.scratch.ghosh.state = 1;
    status->tail.scratch.ghosh.countdown = 60;
    return 1;
}
