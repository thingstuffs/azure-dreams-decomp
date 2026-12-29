#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"
#include "shared/town_building_ids.h"

/* Sets F_sbs32_pad16 if the casino stands and pad17 if the theater does. Returns 1 with pad18 set if pad16 and
 * pad32, or pad17 and pad30, are set (the second pair also sets pad28 and pad29); else reserves town stream 15 and
 * returns 0. */
s32 update_sbs32_flags_or_reserve_sequence_0f(void) {
    set_script_flag_sbs32_pad34();
    if (is_building_in_slot_first_byte(TOWN_BUILDING_CASINO) != 0) {
        set_script_flag_bit(F_sbs32_pad16);
    }
    if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) != 0) {
        set_script_flag_bit(F_sbs32_pad17);
    }
    if (get_script_flag_mask(F_sbs32_pad16) != 0 && get_script_flag_mask(F_sbs32_pad32) != 0) {
        set_script_flag_bit(F_sbs32_pad18);
        return 1;
    }
    if (get_script_flag_mask(F_sbs32_pad17) != 0 && get_script_flag_mask(F_sbs32_pad30) != 0) {
        set_script_flag_bit(F_sbs32_pad18);
        set_script_flag_bit(F_sbs32_pad28);
        set_script_flag_bit(F_sbs32_pad29);
        return 1;
    }
    town_scene_root->services->town_seq_reserve(0xF, 0x200);
    return 0;
}
