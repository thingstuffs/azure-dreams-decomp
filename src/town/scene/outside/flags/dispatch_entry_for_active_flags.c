#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"

/* Both Sero start flags enable the set's choice. Quickstart bypasses the scene gate, otherwise try the choice with
 * the usual gate check. */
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
