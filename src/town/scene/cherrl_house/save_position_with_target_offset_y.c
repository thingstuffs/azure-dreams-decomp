#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"


/* Saves the player's position, Y plus 32, in script variables 4 and 5, then Cherrl's position in 6 and 7. */
void save_position_with_target_offset_y(void) {
    TownPositionState *first_x_state;
    TownPositionState *first_y_state;
    TownPositionState *second_x_state;
    TownPositionState *second_y_state;

    town_scene_root->services->player_now_pos_get(0);
    first_x_state = town_scene_root->position;
    first_x_state->script_var_4 = first_x_state->x;
    first_y_state = town_scene_root->position;
    first_y_state->script_var_5 = first_y_state->y + 0x20;
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_CHERRL);
    second_x_state = town_scene_root->position;
    second_x_state->script_var_6 = second_x_state->x;
    second_y_state = town_scene_root->position;
    second_y_state->script_var_7 = second_y_state->y;
}
