#include "script_symbols.h"
#include "town/scene/flags.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/player/state.h"

/* If F_sbs22_pad28 is set, call set_current_entry_script_flag and return apply_choice_flag_if_unblocked(set,
 * entry_index). Otherwise set the row's script flag and return 1. */
s32 run_sbs22_pad28_hooks_or_mark_choice(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad28) != 0) {
        set_current_entry_script_flag();
        result = apply_choice_flag_if_unblocked(set, entry_index);
    } else {
        set_flag_from_indexed_entry(set, entry_index);
        result = 1;
    }

    return result;
}
