#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



/* Checks whether the actor's action ID equals the expected value. */
s32 is_large_beldo_action(s32 expected_value) {
    ActorRecord *actor = NODE_BODY(beldo_actor_node);

    return actor->action_id == expected_value;
}
