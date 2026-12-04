#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Calls get_script_flag_mask with ID 0x63C. */
void get_script_flag_sbs14_pad24(void) {
    get_script_flag_mask(F_sbs14_pad24);
}
