#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"


/* Saves the player's position, Y plus 32, in script variables 4 and 5, then Cherrl's position in 6 and 7. */
void save_position_with_target_offset_y(void) {
    ScriptVariableBlock *first_x_state;
    ScriptVariableBlock *first_y_state;
    ScriptVariableBlock *second_x_state;
    ScriptVariableBlock *second_y_state;

    town_scene_root->services->player_now_pos_get(0);
    first_x_state = town_scene_root->position;
    first_x_state->variables[TOWN_VAR_AUX_X] = first_x_state->variables[TOWN_VAR_X];
    first_y_state = town_scene_root->position;
    first_y_state->variables[TOWN_VAR_AUX_Y] = first_y_state->variables[TOWN_VAR_Y] + 0x20;
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_CHERRL);
    second_x_state = town_scene_root->position;
    second_x_state->variables[6] = second_x_state->variables[TOWN_VAR_X];
    second_y_state = town_scene_root->position;
    second_y_state->variables[7] = second_y_state->variables[TOWN_VAR_Y];
}
