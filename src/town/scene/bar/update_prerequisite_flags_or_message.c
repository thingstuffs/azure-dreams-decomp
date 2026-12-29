#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"
#include "shared/town_building_ids.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Mark the casino and theater in pad16 and pad17. Set pad18 and return 1 for pad16 with pad32. Otherwise pad17 with
 * pad30 sets pad18, pad28 and pad29 and returns 1. If neither passes, reserve stream 15 and return 0. */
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
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
    return 0;
}
