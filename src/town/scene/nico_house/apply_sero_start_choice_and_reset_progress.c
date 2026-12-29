#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/record_actions.h"
#include "town/scene/object.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/state_data.h"


/* Runs Sero's start choice when F_s34_sero_quickstart or F_s34_sero_start is set, and returns 1 if it was applied.
 * The entry's progress is reset, for the second flag only when it was applied. */
s32 apply_sero_start_choice_and_reset_progress(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    result = 0;
    if (get_script_flag_mask(F_s34_sero_quickstart) != 0) {
        set_script_flag_bit(set->entry_flag);
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        return apply_choice_flag_if_entry_flagged(set, entry_index);
    }
    if (get_script_flag_mask(F_s34_sero_start) != 0) {
        set_script_flag_bit(set->entry_flag);
        result = apply_choice_flag_if_unblocked(set, entry_index);
        if (result != 0) {
            town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        }
    }
    return result;
}
