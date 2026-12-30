#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene.h"
/*
 * Sets the entry_flag of the set when F_niko_selro_asa is set, then forwards the set and
 * entry index to apply_choice_flag_if_entry_flagged.
 */
s32 process_nico_selro_asa_request(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_niko_selro_asa) != 0) set_script_flag_bit(set->entry_flag);
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
