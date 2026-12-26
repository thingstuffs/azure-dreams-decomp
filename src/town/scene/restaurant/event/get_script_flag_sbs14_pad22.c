#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Calls get_script_flag_mask with ID 0x63A. */
s32 get_script_flag_sbs14_pad22(void) {
    return get_script_flag_mask(F_sbs14_pad22);
}
