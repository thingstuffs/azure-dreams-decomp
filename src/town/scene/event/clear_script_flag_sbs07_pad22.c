#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/event.h"

/* Clears script flag F_sbs07_pad22. */
void clear_script_flag_sbs07_pad22(void) {
    clear_script_flag_bit(F_sbs07_pad22);
}
