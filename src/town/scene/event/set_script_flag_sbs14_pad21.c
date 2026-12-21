#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with ID 0x639. */
void set_script_flag_sbs14_pad21(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs14_pad21);
}
