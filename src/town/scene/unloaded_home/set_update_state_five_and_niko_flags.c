#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Sets scene_update_state to 5. If F_sero_end is set, sets F_niko_selro_asa, clears Fp_niko_kenkatyu and returns 0,
 * else 1. */
s32 set_update_state_five_and_nico_flags(void) {
    scene_update_state = HOME_UPDATE_NIKO_MORNING;
    if (get_script_flag_mask(F_sero_end) != 0) {
        set_script_flag_bit(F_niko_selro_asa);
        clear_script_flag_bit(Fp_niko_kenkatyu);
        return 0;
    }
    return 1;
}
