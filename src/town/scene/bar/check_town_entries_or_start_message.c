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

/* Sets F_sbs32_pad29 and returns 1 if F_sbs32_pad32 is clear or pad30 and pad17 are set; else reserves town stream
 * 0xF and returns 0. */
s32 check_bar_flags_or_reserve_sequence(void) {
    TownServiceTable *callback_object;

    set_script_flag_sbs32_pad34();
    if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) != 0) {
        set_script_flag_bit(F_sbs32_pad17);
    }

    if ((get_script_flag_mask(F_sbs32_pad32) == 0) ||
        ((get_script_flag_mask(F_sbs32_pad30) != 0) && (get_script_flag_mask(F_sbs32_pad17) != 0))) {
        set_script_flag_bit(F_sbs32_pad29);
        return 1;
    }

    callback_object = town_scene_root->services;
    callback_object->town_seq_reserve(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
    return 0;
}
