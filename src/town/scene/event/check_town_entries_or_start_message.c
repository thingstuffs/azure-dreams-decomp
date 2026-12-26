#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"

/* Checks town event conditions and invokes the town callback if they allow it. */
s32 check_town_entries_or_start_message(void) {
    TownServiceTable *callback_object;

    set_script_flag_sbs32_pad34();
    if (town_pair_table_has_first(0xB) != 0) {
        set_script_flag_bit(F_sbs32_pad17);
    }

    if ((get_script_flag_mask(F_sbs32_pad32) == 0) ||
        ((get_script_flag_mask(F_sbs32_pad30) != 0) && (get_script_flag_mask(F_sbs32_pad17) != 0))) {
        set_script_flag_bit(F_sbs32_pad29);
        return 1;
    }

    callback_object = town_scene_root->services;
    callback_object->town_seq_reserve(0xF, 0x200);
    return 0;
}
