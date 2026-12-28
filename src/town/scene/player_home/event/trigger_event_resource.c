#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"


/* Sets script flag F_sbs01_pad11. */
void set_sbs01_pad11_flag(void) {
    set_script_flag_bit(F_sbs01_pad11);
}
