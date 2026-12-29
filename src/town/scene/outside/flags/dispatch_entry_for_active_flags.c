#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"

/* Either Sero start flag sets the entry flag. Quickstart skips this choice immediately. Otherwise the scene gate
 * must be clear for the entry flag to skip it. */
s32 dispatch_entry_for_active_flags(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_s34_sero_quickstart) != 0) {
        set_script_flag_bit(set->entry_flag);
        return apply_choice_flag_if_entry_flagged(set, entry_index);
    }
    if (get_script_flag_mask(F_s34_sero_start) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
