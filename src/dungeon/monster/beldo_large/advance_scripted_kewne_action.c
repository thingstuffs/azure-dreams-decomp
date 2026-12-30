#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"

void advance_scripted_kewne_action(void) {
    ActorRecord *actor = NODE_BODY(beldo_script_node);
    actor->action_timer = 0;
    actor->action_id++;
}
