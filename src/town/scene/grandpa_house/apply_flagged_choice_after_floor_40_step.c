#include "town/scene/flags.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Calls set_current_entry_script_flag if floor 40 has been reached, then returns what
 * apply_choice_flag_if_entry_flagged does for the row. */
s32 apply_flagged_choice_after_floor_40_step(SceneObjectSet *set, s32 entry_index, s32 unused_value) {
    if (get_deepest_floor() >= 40) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
