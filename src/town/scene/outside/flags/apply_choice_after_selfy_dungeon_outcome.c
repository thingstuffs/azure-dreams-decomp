#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene.h"

s32 apply_choice_after_selfi_dungeon_outcome(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_dungeon_tasuketa) != 0 ||
        get_script_flag_mask(F_selfy_dungeon_tasukenai) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
