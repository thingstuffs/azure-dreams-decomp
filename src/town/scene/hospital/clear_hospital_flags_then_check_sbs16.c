#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/* Clear F_hos_first_cheriru and F_hos_first_hush. If F_sbs16_top is set and F_sbs16_pad00 clear, set F_sbs16_pad02
 * and return 1; else 0. */
s32 clear_hospital_flags_then_check_sbs16(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    if (get_script_flag_mask(F_sbs16_top) == 0) {
        return 0;
    }
    if (get_script_flag_mask(F_sbs16_pad00) != 0) {
        return 0;
    }
    set_script_flag_bit(F_sbs16_pad02);
    return 1;
}
