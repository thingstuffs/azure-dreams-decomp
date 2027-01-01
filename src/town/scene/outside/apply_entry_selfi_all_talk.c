#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"

s32 apply_entry_selfi_all_talk(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_all_talk_dungeon) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
