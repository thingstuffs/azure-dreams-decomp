/* Applies fixed position-trace parameters and sets two linked record states. */
#include "town/scene/outside/blend_position_trace_positive.h"
#include "town/scene.h"


/* Calls blend_position_and_trace with the fixed parameters (7, 1, 1, 2). */
void blend_position_trace_positive(void) {
    blend_position_and_trace(7, 1, 1, 2);
}

/* Calls blend_position_and_trace with fixed arguments (7, 1, -1, 2). */
void blend_position_trace_negative(void) {
    blend_position_and_trace(7, 1, -1, 2);
}

/* Set the scene position to X 0x15, Y 0x12. */
void set_scene_xy_to_fixed_spot(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 0x15;
    town_scene_root->position->variables[TOWN_VAR_Y] = 0x12;
}
