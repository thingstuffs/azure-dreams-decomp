#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls get_script_flag_mask with F_bar_pad01 and returns its result. */
s32 get_script_flag_bar_pad01(void) { return get_script_flag_mask(F_bar_pad01); }
