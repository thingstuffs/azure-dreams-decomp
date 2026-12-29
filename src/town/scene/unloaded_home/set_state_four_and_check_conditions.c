#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Set scene_update_state to 4; return 0 if F_sbs01_pad09 is set and F_sbs01_pad10 is clear, else 1. */
s32 set_state_four_and_check_conditions(void) {
    s32 pad10_flag;
    s32 ret;

    scene_update_state = HOME_UPDATE_CHECK_RETURN;
    if (get_script_flag_mask(F_sbs01_pad09) != 0) {
        pad10_flag = get_script_flag_mask(F_sbs01_pad10);
        ret = 0;
        if (pad10_flag == 0) {
            return ret;
        }
    }
    ret = 1;

    return ret;
}

/* The return value goes through the local ret to match the original. */
