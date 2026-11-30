#include "script_symbols.h"
#include "common.h"

extern s32 set_script_flag_bit(s32); /* Unprototyped: retail call passes more arguments than the callee reads */
/* Calls is_bar_top_flag_set with F_sbs07_pad22 and returns its result. */
#include "modules/town_ovl_3fe0d0_p00.h"

s32 set_script_flag_sbs07_pad22(void) { return set_script_flag_bit(F_sbs07_pad22); }
