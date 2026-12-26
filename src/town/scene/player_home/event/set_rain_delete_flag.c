#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Calls func_8001E578 with 0xA1. */
void set_rain_delete_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_tw_rain_del);
}
