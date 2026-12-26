#include "town/scene/flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Advance the town scene: finish early on flag 0x1068, else arm the 0x949/0x94A record or run the step check, then hand back to the scene callback. */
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
        if (apply_selected_entry_values(kind, entry_index) != 0) {
            return 1;
        }
    }
    services = town_scene_root->services;
    first_arg = 0xF;
    services->town_seq_reserve(first_arg, 0x200);
    return 0;
}

