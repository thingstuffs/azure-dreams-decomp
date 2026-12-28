#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/player/state.h"

/* While F_sbs22_pad29 is clear, sets the entry's flag and returns 1; else handles it one of two ways: deepest floor
 * below 26, or deeper. */
s32 pass_entry_unless_pad29_set(struct SceneObjectSet *slot_index, s32 slot_value) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad29) == 0) {
        set_flag_from_indexed_entry(slot_index, slot_value);
        return 1;
    }

    if (get_deepest_floor() < 0x1A) {
        result = apply_choice_flag_if_unblocked(slot_index, slot_value);
    } else {
        result = apply_choice_flag_if_entry_flagged(slot_index, slot_value);
    }
    return result;
}
