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
s32 run_object_handler_and_clear_entry(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    result = 0;
    if (get_script_flag_mask(F_s34_sero_quickstart) != 0) {
        set_script_flag_bit(set->entry_flag);
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        return process_checked_entry(set, entry_index);
    }
    if (get_script_flag_mask(F_s34_sero_start) != 0) {
        set_script_flag_bit(set->entry_flag);
        result = apply_selected_entry_values(set, entry_index);
        if (result != 0) {
            town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        }
    }
    return result;
}
