#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/player/state.h"

/*
 * With F_sbs22_pad29 set, clear fur_shop_first_response_used and return apply_choice_flag_if_entry_flagged's result; else set the
 * row's flag and return 1.
 */
s32 process_entry_if_sbs22_pad29(struct SceneObjectSet *set, s32 entryIndex) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad29) != 0) {
        fur_shop_first_response_used = 0;
        result = apply_choice_flag_if_entry_flagged(set, entryIndex);
    } else {
        set_flag_from_indexed_entry(set, entryIndex);
        result = 1;
    }
    return result;
}
