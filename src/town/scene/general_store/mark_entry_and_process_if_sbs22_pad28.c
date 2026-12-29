#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/player/state.h"

/*
 * While F_sbs22_pad28 is set, runs func_80019880 and returns func_80019814 of the supplied values;
 * otherwise applies the signed indexed value and returns one.
 */
s32 run_sbs22_pad28_hooks_or_mark_choice(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    if (get_script_flag_mask(F_sbs22_pad28) != 0) {
        func_80019880();
        result = func_80019814(set, entry_index);
    } else {
        set_flag_from_indexed_entry(set, entry_index);
        result = 1;
    }

    return result;
}
