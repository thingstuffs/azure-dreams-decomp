#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"


// If Frg_vivian_fine is set, sets F_sbs32_pad37 and F_sbs32_pad20 and returns 1; else reserves town stream 14 and
// returns 0.
s32 check_vivian_fine_or_reserve_sequence_0e(void) {
    s32 checkPassed;

    set_script_flag_sbs32_pad34();

    if (get_script_flag_mask(Frg_vivian_fine) == 0) {
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
        checkPassed = 0;
    } else {
        set_script_flag_bit(F_sbs32_pad37);
        set_script_flag_bit(F_sbs32_pad20);
        checkPassed = 1;
    }
    return checkPassed;
}
