#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"



/* Scale the linked record's value by 64 and add 0x220. */
s32 scale_scene_position_x(void) {
    ScriptVariableBlock *position;

    position = town_scene_root->position;
    position->variables[TOWN_VAR_X] = (position->variables[TOWN_VAR_X] << 6) + 0x220;
    return position->variables[TOWN_VAR_X];
}
