#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"


/* Calls func_8001E578 with 0x400. */
void trigger_event_resource_400_again(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs01_pad11);
}
