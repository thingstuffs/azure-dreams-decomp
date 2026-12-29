#include "town/scene/script_hooks.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"

#include "town/data.h"

/* Set selected_dish_index from the subtype of the record at the script root's current row. */
/* The shop restores this script before control returns to the calling event. */
void set_selected_row_from_object_lookup(void) {
    selected_dish_index = scene_command_records[town_scene_root->position->variables[TOWN_VAR_ROW]].subtype;
}
