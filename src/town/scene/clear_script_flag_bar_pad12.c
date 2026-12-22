#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Clears script flag F_bar_pad12. */
void clear_script_flag_bar_pad12(void) {
    clear_script_flag_bit(F_bar_pad12);
}
