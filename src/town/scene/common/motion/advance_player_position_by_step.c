#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"



/* Move the scene position by the X and Y steps held in script variables 4 and 5. */
void advance_player_position_by_step(void) {
    ScriptVariableBlock *x_state;
    ScriptVariableBlock *y_state;

    x_state = town_scene_root->position;
    x_state->variables[TOWN_VAR_X] += x_state->variables[TOWN_VAR_AUX_X];
    y_state = town_scene_root->position;
    y_state->variables[TOWN_VAR_Y] += y_state->variables[TOWN_VAR_AUX_Y];
}
