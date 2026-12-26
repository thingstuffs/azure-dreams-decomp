#include "town/data.h"
#include "town/scene/data_access.h"
#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/theater_event_data.h"





/* Initializes the data pointer, conditionally selects a data source, and dispatches an action. */
void select_scene_action_data(void) {
    theater_active_sets = theater_object_sets;
    if (get_script_flag_mask(F_sbs11_pad31) != 0) {
        if (get_script_flag_mask(F_sbs11_pad28) != 0) {
            town_scene_root->position->default_script =
                &theater_scene_entry_default_script;
        } else {
            town_scene_root->position->default_script =
                &theater_scene_entry_alternate_default_script;
        }
        clear_script_flag_bit(F_sbs11_pad31);
        return;
    }
    clear_script_flag_bit(F_sbs11_pad33);
}
