#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Clears script flag F_sbs07_pad23. */
void clear_script_flag_sbs07_pad23(void) {
    clear_script_flag_bit(F_sbs07_pad23);
}
