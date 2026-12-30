#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"

/* Clears script flag F_sbs11_pad01. */
void clear_script_flag_sbs11_pad01(void) {
    clear_script_flag_bit(F_sbs11_pad01);
}
