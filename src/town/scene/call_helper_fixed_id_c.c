#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with Ft_cheriru_love. */
void set_cherrl_love_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) { set_script_flag_bit(Ft_cheriru_love); }
