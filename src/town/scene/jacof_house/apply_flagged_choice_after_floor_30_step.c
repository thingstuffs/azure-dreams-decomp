#include "town/scene/jacof_house/apply_flagged_choice_after_floor_30_step.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/player.h"

/* Runs set_current_entry_script_flag when the deepest floor is at least 30, then returns the result of processing the
 * entry. */
s32 apply_flagged_choice_after_floor_30_step(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 30) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
