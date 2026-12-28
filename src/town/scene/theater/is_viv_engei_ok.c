#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Returns nonzero when script flag F_viv_engei_ok is set. */
s32 is_viv_theater_ok(void) {
    return get_script_flag_mask(F_viv_engei_ok) != 0;
}
