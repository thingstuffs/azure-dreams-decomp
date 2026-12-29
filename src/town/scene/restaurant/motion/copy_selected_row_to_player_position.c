#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/script_hooks.h"

/* Put the selected restaurant dish's number in script variable 0. */
void store_selected_dish_in_script_var(void) {
    ScriptVariableBlock *position = town_scene_root->position;
    position->variables[0] = restaurant_dishes[selected_dish_index].dish_number;
}
