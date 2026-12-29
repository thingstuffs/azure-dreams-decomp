#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"



/* Clears F_hos_first_cheriru and F_hos_first_hush. If the flags for hospital scene 6 pass, sets F_sbs16_pad03 and
 * returns 1; else reserves town stream 16 and returns 0. */
s32 check_hospital_scene06_prerequisites(void)
{
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);

    if (get_script_flag_mask(F_sbs16_top) != 0 &&
        get_script_flag_mask(F_sbs16_pad00) == 0 &&
        get_script_flag_mask(Fr_hospital_scene06) != 0) {
        set_script_flag_bit(F_sbs16_pad03);
        return 1;
    }

    town_scene_root->services->town_seq_reserve(TOWN_STREAM_HOSPITAL, AUDIO_PLAY_SEQUENCE);
    return 0;
}
