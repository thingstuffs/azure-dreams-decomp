#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"



/* Moves the scene position 0x20 along X. */
void advance_scene_position_x(void) {
    ScriptVariableBlock *position;

    position = town_scene_root->position;
    position->variables[TOWN_VAR_X] += 0x20;
}
