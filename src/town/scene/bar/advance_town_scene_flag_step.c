#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Return 1, clearing F_sbs32_pad25, if that flag, which carrying the Blue Cape clears first, and the entry check
 * pass; else reserve town stream 14 and return 0. */
s32 try_okami_cape_choice_or_reserve_sequence(SceneObjectSet *kind, s32 entry_index) {
    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();

    if (get_script_flag_mask(F_sbs32_pad25) != 0) {
        func_80019988();
        if (apply_choice_flag_if_unblocked(kind, entry_index) != 0) {
            clear_script_flag_bit(F_sbs32_pad25);
            return 1;
        }
    }

    town_scene_root->services->town_seq_reserve(0xE, 0x200);
    return 0;
}
