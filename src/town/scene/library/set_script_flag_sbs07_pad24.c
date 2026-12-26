#include "town/player/state.h"
#include "script_symbols.h"
#include "town/scene/script_hooks.h"

void set_script_flag_sbs07_pad24(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs07_pad24);
}
