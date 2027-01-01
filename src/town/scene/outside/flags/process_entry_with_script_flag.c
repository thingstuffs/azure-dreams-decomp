#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"

/* Sets the set's entry flag if script flag 0x1455 is set, then processes the entry. */
s32 apply_flagged_choice_marking_when_nico_selro_asa(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_niko_selro_asa) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
