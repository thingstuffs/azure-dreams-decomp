#include "town/player.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"

/* Clears flag Ftt_pad127. */
void call_clear_script_flag_bit(void) {
    clear_script_flag_bit(Ftt_pad127);
}
