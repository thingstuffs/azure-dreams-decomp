#include "script_symbols.h"
#include "common.h"

extern s32 clear_script_flag_bit(s32);
/* Calls func_800188CC with F_sbs07_pad27 and returns its result. */
#include "modules/town_ovl_5ff1d0.h"

s32 clear_script_flag_sbs07_pad27(void) { return clear_script_flag_bit(F_sbs07_pad27); }
