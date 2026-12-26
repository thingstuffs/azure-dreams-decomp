#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Calls get_script_flag_mask with F_sbs14_pad23 and returns its result. */
s32 get_script_flag_sbs14_pad23(void) { return get_script_flag_mask(F_sbs14_pad23); }
