#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Clears F_cheriru_first_cheriru and F_cheriru_first_nadia; if the scene 08 conditions hold, sets F_sbs24_pad02 and
 * returns 1, else 0. */
s32 check_cherrl_scene08_prerequisites(void) {
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    if (get_script_flag_mask(F_sbs24_top) != 0) {
        if (get_script_flag_mask(F_sbs24_pad00) == 0) {
            if (get_script_flag_mask(Fr_cheriru_scene08) != 0) {
                set_script_flag_bit(F_sbs24_pad02);
                return 1;
            }
        }
    }
    return 0;
}
