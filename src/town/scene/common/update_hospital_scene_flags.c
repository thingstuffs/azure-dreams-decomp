#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* If Fr_cheriru_scene03 is set, set Fr_hospital_scene00 and return 1; else clear F_hos_first_cheriru and
 * F_hos_first_hush and return 0. */
s32 update_hospital_scene_flags(void) {
    if (get_script_flag_mask(Fr_cheriru_scene03) != 0) {
        set_script_flag_bit(Fr_hospital_scene00);
        return 1;
    }

    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    return 0;
}
