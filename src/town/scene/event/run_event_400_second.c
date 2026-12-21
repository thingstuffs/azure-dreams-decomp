#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town.h"


/* Sets F_sbs01_pad11. */
void run_event_400(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs01_pad11);
}
