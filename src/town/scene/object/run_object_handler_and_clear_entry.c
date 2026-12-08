#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/record_actions.h"
#include "town/scene/object.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/state_data.h"


/* Runs the selected object handler and clears the current entry status. */
s32 run_object_handler_and_clear_entry(TownObjectSet *object, s32 context) {
    s32 result;

    result = 0;
    if (get_script_flag_mask(F_s34_sero_quickstart) != 0) {
        set_script_flag_bit(object->entry_flag);
        ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state = 0;
        return process_checked_entry(object, context);
    }
    if (get_script_flag_mask(F_s34_sero_start) != 0) {
        set_script_flag_bit(object->entry_flag);
        result = apply_selected_entry_values(object, context);
        if (result != 0) {
            ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state = 0;
        }
    }
    return result;
}
