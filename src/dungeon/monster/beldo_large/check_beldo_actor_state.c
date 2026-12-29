#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



s32 is_large_beldo_action(s32 action_id) {
    ActorRecord *actor = NODE_BODY(beldo_actor_node);

    return actor->action_id == action_id;
}
