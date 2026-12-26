#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/motion.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Copy the selected entry value to the current object's destination field. */
void copy_selected_row_to_player_position(void) {
    TownPositionState *position = town_scene_root->position;
    position->script_var_0 = restaurant_dishes[selected_dish_index].dish_number;
}
