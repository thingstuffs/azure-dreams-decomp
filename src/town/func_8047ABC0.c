#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "m2c_compat.h"

extern M2C_UNK D_8001A054;

/* Sets F_sbs01_pad14 and returns the fixed response address. */
s32 *set_script_flag_sbs01_pad14(void) {
    set_script_flag_bit(F_sbs01_pad14);
    return &D_8001A054;
}
