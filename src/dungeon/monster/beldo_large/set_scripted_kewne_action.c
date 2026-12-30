#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"

/* Select Kewne's scripted action in the Beldo scene and clear its phase and timer. */
void set_scripted_kewne_action(s32 action_id) {
    ActorRecord *actor = NODE_BODY(beldo_script_node);
    actor->action_id = action_id;
    actor->action_phase = 0;
    actor->action_timer = 0;
}
