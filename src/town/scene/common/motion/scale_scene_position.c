#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"



/* Scale both position components by 64 and add the 0x220 offset. */
void scale_scene_position(void) {
    ScriptVariableBlock *first_position;
    ScriptVariableBlock *second_position;

    first_position = town_scene_root->position;
    first_position->variables[TOWN_VAR_X] = (first_position->variables[TOWN_VAR_X] << 6) + 0x220;
    second_position = town_scene_root->position;
    second_position->variables[TOWN_VAR_Y] = (second_position->variables[TOWN_VAR_Y] << 6) + 0x220;
}
