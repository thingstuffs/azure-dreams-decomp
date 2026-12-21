#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"



/* Return whether the actor script is inactive. */
s32 is_first_entry_field_zero(void) {
    ActorRecord *control = NODE_BODY(beldo_actor_nodes);

    return control->tail.scratch.beldo_large.script_active == 0;
}
