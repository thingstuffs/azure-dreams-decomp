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

/* Sets up the restaurant scene: clears F_sbs14_pad02 and selects the object sets, the event data of the current
 * entry and the default script. */
void init_restaurant_entries_and_default_script(void) {
    clear_script_flag_sbs14_pad02();
    restaurant_active_sets = restaurant_object_sets;
    restaurant_selected_event_address = &town_scene_root->event_data[town_scene_root->entry_index];
    town_scene_root->position->default_script = restaurant_default_script;
}
