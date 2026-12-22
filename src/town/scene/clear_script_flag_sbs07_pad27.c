#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Clears script flag F_sbs07_pad27. */
#include "modules/town_ovl_5ff1d0.h"

void clear_script_flag_sbs07_pad27(void) {
    clear_script_flag_bit(F_sbs07_pad27);
}
