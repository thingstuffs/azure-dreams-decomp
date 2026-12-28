#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"



/* Move the scene position by the X and Y steps held in script_var_4 and script_var_5. */
void advance_player_position_by_step(void) {
    TownPositionState *x_state;
    TownPositionState *y_state;

    x_state = town_scene_root->position;
    x_state->x += x_state->script_var_4;
    y_state = town_scene_root->position;
    y_state->y += y_state->script_var_5;
}
