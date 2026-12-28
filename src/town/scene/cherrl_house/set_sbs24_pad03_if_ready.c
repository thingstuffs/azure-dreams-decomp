#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/* Clear F_cheriru_first_cheriru and F_cheriru_first_nadia. If F_sbs24_top and Fr_cheriru_scene09 are set,
 * F_sbs24_pad00 clear: set F_sbs24_pad03, return 1. */
s32 set_sbs24_pad03_if_ready(void)
{
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    if ((get_script_flag_mask(F_sbs24_top) != 0) &&
        (get_script_flag_mask(F_sbs24_pad00) == 0) &&
        (get_script_flag_mask(Fr_cheriru_scene09) != 0)) {
        set_script_flag_bit(F_sbs24_pad03);
        return 1;
    }
    return 0;
}
