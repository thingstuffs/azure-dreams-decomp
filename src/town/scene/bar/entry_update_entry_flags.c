#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/record_actions.h"
#include "town/player/state.h"
#include "town/scene/flags/event_checks.h"

/* Return 1, clearing F_sbs32_pad25, if that flag is set and the entry check passes; else reserve town stream 15 and
 * return 0. */
s32 update_and_test_pending_entry_flags(SceneObjectSet *kind, s32 entry_index) {
    TownResourceContext *root;

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad25) != 0) {
        func_80019988();
        if (apply_choice_flag_if_unblocked(kind, entry_index) != 0) {
            clear_script_flag_bit(F_sbs32_pad25);
            return 1;
        }
    }

    root = town_scene_root;
    root->services->town_seq_reserve(0xF, 0x200);
    return 0;
}
