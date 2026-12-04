#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with argument 0x626. */
void set_script_flag_sbs14_pad02(void) {
    set_script_flag_bit(F_sbs14_pad02);
}
