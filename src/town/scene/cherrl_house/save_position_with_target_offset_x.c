#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"



/* Saves the player's position, X plus 32, in script variables 4 and 5, then Cherrl's position in 6 and 7. */
void save_position_with_target_offset_x(void) {
    TownPositionState *offset_x_state;
    TownPositionState *offset_y_state;
    TownPositionState *saved_x_state;
    TownPositionState *saved_y_state;

    town_scene_root->services->player_now_pos_get(0);
    offset_x_state = town_scene_root->position;
    offset_x_state->script_var_4 = offset_x_state->x + 0x20;
    offset_y_state = town_scene_root->position;
    offset_y_state->script_var_5 = offset_y_state->y;
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_CHERRL);
    saved_x_state = town_scene_root->position;
    saved_x_state->script_var_6 = saved_x_state->x;
    saved_y_state = town_scene_root->position;
    saved_y_state->script_var_7 = saved_y_state->y;
}
