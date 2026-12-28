#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/* Clear F_hos_first_cheriru and F_hos_first_hush, set Ft_tai; if Fp_cheriru_kangofu is set, set F_sbs16_pad06 and
 * return 1, else 0. */
s32 clear_hospital_first_flags_set_tai(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    set_script_flag_bit(Ft_tai);
    if (get_script_flag_mask(Fp_cheriru_kangofu) != 0) {
        set_script_flag_bit(F_sbs16_pad06);
        return 1;
    }
    return 0;
}
