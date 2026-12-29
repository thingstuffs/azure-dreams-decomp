#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"
#include "shared/town_building_ids.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

/* Sets F_sbs32_pad34, and pad17 if the theater stands. With pad32 clear sets pad28 and returns 1; with pad32 set
 * returns 1 if pad28 is set, else sets pad24, reserves town stream 14 and returns 0. */
s32 update_sbs32_flags_or_reserve_sequence(void) {
    TownServiceTable *callback_owner;
    s32 status;

    set_script_flag_sbs32_pad34();
    if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) != 0) {
        set_script_flag_bit(F_sbs32_pad17);
    }

    if (get_script_flag_mask(F_sbs32_pad32) == 0) {
        set_script_flag_bit(F_sbs32_pad28);
        return 1;
    }

    if (get_script_flag_mask(F_sbs32_pad28) == 0) {
        set_script_flag_bit(F_sbs32_pad24);
        callback_owner = town_scene_root->services;
        callback_owner->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
        status = 0;
    } else {
        status = 1;
    }
    return status;
}
