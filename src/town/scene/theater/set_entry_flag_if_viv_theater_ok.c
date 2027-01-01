#include "script_symbols.h"
#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Clears F_sbs11_pad25; if F_viv_engei_ok is set, applies set_indexed_choice_flag to the choice and returns 1, else
 * 0. */
s32 set_entry_flag_if_viv_theater_ok(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    clear_script_flag_bit(F_sbs11_pad25);
    if (get_script_flag_mask(F_viv_engei_ok) == 0) {
        result = 0;
    } else {
        set_indexed_choice_flag(set, entry_index);
        result = 1;
    }

    return result;
}
