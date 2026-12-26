#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Advance the town scene: clear flag 0x943 when it is set and the step check passes, otherwise hand back to the scene callback. */
s32 advance_town_scene_flag_step(SceneObjectSet *kind, s32 entry_index) {
    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();

    if (get_script_flag_mask(F_sbs32_pad25) != 0) {
        func_80019988();
        if (apply_selected_entry_values(kind, entry_index) != 0) {
            clear_script_flag_bit(F_sbs32_pad25);
            return 1;
        }
    }

    town_scene_root->services->town_seq_reserve(0xE, 0x200);
    return 0;
}
