#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"





/* Clears the hospital first-visit flags; sets F_sbs16_pad04 and returns 1 after F_sbs16_top while pad00 is clear,
 * else reserves stream 0x10 and returns 0. */
s32 check_hospital_sbs16_prerequisites(void) {
    TownResourceContext *callback_owner;

    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);

    if (get_script_flag_mask(F_sbs16_top) != 0) {
        if (get_script_flag_mask(F_sbs16_pad00) == 0) {
            set_script_flag_bit(F_sbs16_pad04);
            return 1;
        }
    }
    callback_owner = town_scene_root;
    callback_owner->services->town_seq_reserve(TOWN_STREAM_HOSPITAL, AUDIO_PLAY_SEQUENCE);
    return 0;
}
