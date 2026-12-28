#include "town/scene/flags.h"
#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/service.h"

/* Prepare Okami's cape event and apply the choice: set F_sbs32_pad07 and return 1, or reserve a town sound and stream
 * 14 and return 0. */
s32 prepare_cape_event_and_apply_choice_flags(SceneObjectSet *kind, s32 entry_index)
{
    s32 result;

    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();
    func_80019988();
    if (apply_choice_flag_if_unblocked(kind, entry_index) == 0) {
        call_scene_service_2f4_fixed();
        town_scene_root->services->town_seq_reserve(0xE, 0x200);
        result = 0;
    } else {
        set_script_flag_bit(F_sbs32_pad07);
        result = 1;
    }

    return result;
}

