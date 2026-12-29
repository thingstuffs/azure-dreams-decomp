#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/player/state.h"

/* While F_sbs22_pad29 is clear, sets the entry's flag and returns 1; else handles it one of two ways: deepest floor
 * below 26, or deeper. */
s32 pass_entry_unless_pad29_set(struct SceneObjectSet *set, s32 entry_index) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad29) == 0) {
        set_flag_from_indexed_entry(set, entry_index);
        return 1;
    }

    if (get_deepest_floor() < 0x1A) {
        result = apply_choice_flag_if_unblocked(set, entry_index);
    } else {
        result = apply_choice_flag_if_entry_flagged(set, entry_index);
    }
    return result;
}
