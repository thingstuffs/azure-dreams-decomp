#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"

extern s32 set_script_flag_bit(s32);
/* Calls set_script_flag_bit with F_sbs14_pad23 and returns its result. */
s32 set_script_flag_sbs14_pad23(void) { return set_script_flag_bit(F_sbs14_pad23); }
