#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"


/* Sets script flag F_sbs01_pad11, as set_sbs01_pad11_flag does. */
void set_sbs01_pad11_flag_again(void) {
    set_script_flag_bit(F_sbs01_pad11);
}
