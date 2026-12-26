#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with argument 0x63A. */
void set_script_flag_sbs14_pad22(void) {
    set_script_flag_bit(F_sbs14_pad22);
}
