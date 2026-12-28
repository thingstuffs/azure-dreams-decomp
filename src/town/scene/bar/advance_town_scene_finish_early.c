#include "town/scene/flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Return 1 on Frg_vivian_fine. While F_sbs32_pad31 is clear, set it and the default script; once it is set, return 1
 * on a passed entry check. Otherwise reserve town stream 15 and return 0. */
s32 advance_town_scene_finish_early(SceneObjectSet *kind, s32 entry_index)
{
    TownServiceTable *services;
    s32 first_arg;

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(Frg_vivian_fine) != 0) {
        set_script_flag_bit(F_sbs32_pad37);
        set_script_flag_bit(F_sbs32_pad20);
        return 1;
    }

    if (get_script_flag_mask(F_sbs32_pad31) == 0) {
        if (get_script_flag_mask(F_sbs32_pad32) != 0) {
            TownPositionState *ptr;
            set_script_flag_bit(F_sbs32_pad31);
            ptr = town_scene_root->position;
            ptr->default_script = bar_pad32_set_default_script;
        } else {
            TownPositionState *ptr;
            set_script_flag_bit(F_sbs32_pad31);
            ptr = town_scene_root->position;
            ptr->default_script = bar_pad32_clear_default_script;
        }
    } else {
        func_80019988();
        if (apply_choice_flag_if_unblocked(kind, entry_index) != 0) {
            return 1;
        }
    }
    services = town_scene_root->services;
    first_arg = 0xF;
    services->town_seq_reserve(first_arg, 0x200);
    return 0;
}

