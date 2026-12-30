#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player/state.h"
/*
 * Sets the script flag of the set (entry_flag) while F_s04_niko_step is set, then passes the set and
 * entry index to apply_choice_flag_if_entry_flagged.
 */
s32 process_nico_step_entry(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_s04_niko_step) != 0) set_script_flag_bit(set->entry_flag);
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
