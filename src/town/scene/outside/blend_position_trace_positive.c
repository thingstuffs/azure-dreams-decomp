/* Blend Selfi's position with the player's using a positive or negative weight, or set a fixed X and Y. */
#include "shared/town_person_ids.h"
#include "town/scene/outside/blend_position_trace_positive.h"
#include "town/scene.h"

/* Calls blend_position_and_trace with the fixed parameters (7, 1, 1, 2). */
void blend_position_trace_positive(void) {
    blend_position_and_trace(TOWN_PERSON_SELFI, TOWN_PERSON_PLAYER, 1, 2);
}

/* Calls blend_position_and_trace with fixed arguments (7, 1, -1, 2). */
void blend_position_trace_negative(void) {
    blend_position_and_trace(TOWN_PERSON_SELFI, TOWN_PERSON_PLAYER, -1, 2);
}

/* Set the scene position to X 0x15, Y 0x12. */
void set_scene_xy_to_fixed_spot(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 0x15;
    town_scene_root->position->variables[TOWN_VAR_Y] = 0x12;
}
