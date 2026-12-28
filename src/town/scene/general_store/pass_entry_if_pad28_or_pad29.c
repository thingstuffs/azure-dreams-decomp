#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player/state.h"

/*
 * If F_sbs22_pad28 or F_sbs22_pad29 is set, clears Fp_far_kenkatyu, sets the row's script flag and returns 1; else
 * returns what apply_choice_flag_if_entry_flagged does.
 */
s32 pass_entry_if_pad28_or_pad29(struct SceneObjectSet *set, s32 entry_index) {
    if ((get_script_flag_mask(F_sbs22_pad28) != 0) || (get_script_flag_mask(F_sbs22_pad29) != 0)) {
        clear_script_flag_bit(Fp_far_kenkatyu);
        set_flag_from_indexed_entry(set, entry_index);
        return 1;
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
