#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/* If Fr_hospital_naoruru is set, set F_chriru_mode_home and return 1; else clear F_cheriru_first_cheriru and
 * F_cheriru_first_nadia and return 0. */
s32 update_cherrl_home_mode(void)
{
    if (get_script_flag_mask(Fr_hospital_naoruru) != 0) {
        set_script_flag_bit(F_chriru_mode_home);
        return 1;
    }
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    return 0;
}
