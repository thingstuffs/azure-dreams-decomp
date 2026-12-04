#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls get_script_flag_mask with F_bar_top and returns its result. */
s32 is_bar_top_flag_set(void) { return get_script_flag_mask(F_bar_top); }
