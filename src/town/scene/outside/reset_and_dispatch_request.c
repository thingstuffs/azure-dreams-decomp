#include "script_symbols.h"
#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* From deepest floor 5 on, sets the current entry's script flag; always sets Ftt_pad78 and applies the choice unless
 * it is blocked. */
s32 apply_choice_setting_tt_pad78(SceneObjectSet *set, s32 entry_index) {
    if (get_deepest_floor() >= 5) {
        set_current_entry_script_flag();
    }
    set_script_flag_bit(Ftt_pad78);
    return apply_choice_flag_if_unblocked(set, entry_index);
}
