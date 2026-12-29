#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"

/* Apply the choice; set Ftt_pad136 and return 0 when that gives 0, else clear it and return 1. */
s32 apply_entry_values_tracking_tt_pad136(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    if (apply_choice_flag_if_unblocked(set, entry_index) == 0) {
        set_script_flag_bit(Ftt_pad136);
        result = 0;
    } else {
        clear_script_flag_bit(Ftt_pad136);
        result = 1;
    }
    return result;
}
