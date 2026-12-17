#include "town/player/state.h"
#include "town/scene_entry_sources.h"
#include "script_symbols.h"
#include "common.h"

/* Sets F_sbs01_pad14 and returns the fixed response address. */
s32 *set_script_flag_sbs01_pad14(void) {
    set_script_flag_bit(F_sbs01_pad14);
    return &scene_entry_pad14_response;
}
