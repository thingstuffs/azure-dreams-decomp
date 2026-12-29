#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"

/* Loads the selected table entry and marks the object state with its index. */
void load_beldo_effect_script(s32 entry_index) {
    ActorRecord *actor;

    beldo_command_ticks = 0;
    actor = NODE_BODY(beldo_active_entity);
    beldo_effect_stream = beldo_effect_scripts[entry_index];
    actor->tail.scratch.beldo.script_active = 1;
    actor->tail.scratch.beldo.script_index = entry_index;
}
