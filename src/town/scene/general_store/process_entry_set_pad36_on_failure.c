#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Returns apply_choice_flag_if_entry_flagged's result, setting F_sbs22_pad36 when it fails and clearing it when it succeeds. */
s32 process_entry_set_pad36_on_failure(SceneObjectSet *set, s32 entry_index) {
    s32 status;

    status = apply_choice_flag_if_entry_flagged(set, entry_index);
    if (status == 0) {
        set_script_flag_bit(F_sbs22_pad36);
    } else {
        clear_script_flag_bit(F_sbs22_pad36);
    }
    return status;
}
