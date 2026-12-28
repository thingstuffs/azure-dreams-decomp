#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene.h"


/* With F_sbs11_pad34 set: clears it and two flags, applies the choice, returns 1. Else applies it if the entry flag
 * is set, returning 1 on failure. */
s32 clear_theater_flags_and_apply_choice(SceneObjectSet *set, s32 handler_arg) {
    s32 result;

    if (get_script_flag_mask(F_sbs11_pad34) != 0) {
        clear_script_flag_bit(F_sbs11_pad34);
        clear_script_flag_bit(F_sbs11_pad28);
        clear_script_flag_bit(F_sbs11_pad29);
        apply_choice_flag_if_unblocked(set, handler_arg);
        return 1;
    }

    if (get_script_flag_mask(set->entry_flag) == 0) {
        result = 0;
    } else {
        result = apply_choice_flag_if_unblocked(set, handler_arg) ^ 1;
    }
    return result;
}
