#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/town_pointees.h"
#include "shared/resident_resources.h"

/* Scale the linked object's value at offset 8 by 64 and add 0x220. */
int scale_scene_position_y(void) {
    ScriptVariableBlock *position;
    position = town_scene_root->position;
    position->variables[TOWN_VAR_Y] = (position->variables[TOWN_VAR_Y] << 6) + 0x220;
    return position->variables[TOWN_VAR_Y];
}
