#include "town/player.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"

/* Set F_sbs34_top, F_selfy_get_tamago and Fp_niko_kenkatyu. */
void set_selfi_tamago_and_nico_flags(void) {
    set_script_flag_bit(F_sbs34_top);
    set_script_flag_bit(F_selfy_get_tamago);
    set_script_flag_bit(Fp_niko_kenkatyu);
}
