#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/service.h"

/* Run the three teardown passes; when the check fails, stop the scene object and report failure. */
s32 run_three_teardown_passes(SceneObjectSet *kind, s32 entry_index)
{
    s32 result;

    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();
    func_80019988();
    if (apply_selected_entry_values(kind, entry_index) == 0) {
        call_scene_service_2f4_fixed();
        town_scene_root->services->town_seq_reserve(0xE, 0x200);
        result = 0;
    } else {
        set_script_flag_bit(F_sbs32_pad07);
        result = 1;
    }

    return result;
}

