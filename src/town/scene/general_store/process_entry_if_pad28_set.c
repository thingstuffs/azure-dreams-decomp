#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player/state.h"

/* With F_sbs22_pad28 set, returns apply_choice_flag_if_entry_flagged's result; else sets the row's script flag and returns 1. */
s32 apply_choice_or_mark_by_sbs22_pad28(struct SceneObjectSet *handler_arg_a, s32 handler_arg_b) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad28) != 0) {
        result = apply_choice_flag_if_entry_flagged(handler_arg_a, handler_arg_b);
    } else {
        set_flag_from_indexed_entry(handler_arg_a, handler_arg_b);
        result = 1;
    }
    return result;
}
