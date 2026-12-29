#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Returns nonzero when script flag F_sbs22_pad04 is set. */
s32 get_sbs22_pad04_flag(void) {
    return get_script_flag_mask(F_sbs22_pad04);
}
