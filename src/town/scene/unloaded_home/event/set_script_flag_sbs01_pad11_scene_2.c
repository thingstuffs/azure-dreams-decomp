#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Sets F_sbs01_pad11. */
void run_event_400(void) {
    set_script_flag_bit(F_sbs01_pad11);
}
