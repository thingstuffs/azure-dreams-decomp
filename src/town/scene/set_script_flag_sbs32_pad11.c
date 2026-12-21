#include "script_symbols.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with F_sbs32_pad11. */
void set_script_flag_sbs32_pad11(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) { set_script_flag_bit(F_sbs32_pad11); }
