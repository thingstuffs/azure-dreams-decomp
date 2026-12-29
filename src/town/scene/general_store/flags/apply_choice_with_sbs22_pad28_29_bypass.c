#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/*
 * If F_sbs22_pad28 or F_sbs22_pad29 is set, sets the row's script flag and returns 1; else returns what
 * apply_choice_flag_if_entry_flagged does.
 */
s32 apply_choice_with_sbs22_pad28_29_bypass(struct SceneObjectSet *set, s32 entry_index) {
    if ((get_script_flag_mask(F_sbs22_pad28) != 0) || (get_script_flag_mask(F_sbs22_pad29) != 0)) {
        set_flag_from_indexed_entry(set, entry_index);
        return 1;
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
