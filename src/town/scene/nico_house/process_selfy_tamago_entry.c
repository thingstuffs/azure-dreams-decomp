#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/event.h"

/* Set the entry's flag if F_selfy_get_tamago is set, then process it; return 1, or call reserve_town_stream_11 and
 * return 0. */
s32 process_selfi_tamago_entry(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_get_tamago) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    if (apply_choice_flag_if_entry_flagged(set, entry_index) == 0) {
        reserve_town_stream_11();
        return 0;
    }
    return 1;
}
