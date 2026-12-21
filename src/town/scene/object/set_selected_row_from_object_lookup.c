#include "town/scene/script_hooks.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"

#include "town/data.h"

/* Set the selected record index from the current object's lookup entry. */
/* The shop restores this script before control returns to the calling event. */
void set_selected_row_from_object_lookup(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    selected_scene_row_index = scene_command_records[town_scene_root->position->row_index].subtype;
}
