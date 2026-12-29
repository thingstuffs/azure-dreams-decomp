#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

s32 apply_choice_with_sb34_entry_flag(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_sb34_00) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
