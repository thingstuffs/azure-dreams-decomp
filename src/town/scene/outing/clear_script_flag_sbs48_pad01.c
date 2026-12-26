#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Clears script flag F_sbs48_pad01. */
void clear_script_flag_sbs48_pad01(void) {
    clear_script_flag_bit(F_sbs48_pad01);
}
