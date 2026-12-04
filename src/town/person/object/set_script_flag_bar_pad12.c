#include "script_symbols.h"
#include "common.h"

extern s32 set_script_flag_bit(s32);
/* Calls set_script_flag_bit with F_bar_pad12 and returns its result. */
s32 set_script_flag_bar_pad12(void) { return set_script_flag_bit(F_bar_pad12); }
