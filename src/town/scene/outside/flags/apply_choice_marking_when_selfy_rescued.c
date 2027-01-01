#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"

/* Sets the entry's flag once F_selfy_dungeon_tasukerareta is set, then returns the result of
 * apply_choice_flag_if_unblocked for the entry. */
s32 apply_choice_marking_when_selfi_rescued(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_dungeon_tasukerareta) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
