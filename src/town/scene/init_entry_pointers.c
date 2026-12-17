#include "town/scene/event_buffer_data.h"
#include "town/scene/event/restaurant_mode_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/event.h"

extern M2C_UNK restaurant_cell_record_entries;
extern M2C_UNK restaurant_default_script;

/* Initializes data pointers and computes the selected eight-byte entry address. */
void init_entry_pointers(void) {
    clear_script_flag_sbs14_pad02();
    scene_current_cell_pointer = &restaurant_cell_record_entries;
    restaurant_selected_event_address = ((s32)town_scene_root->event_data)
    + (town_scene_root->entry_index * 8);
    town_scene_root->position->default_script = &restaurant_default_script;
}
