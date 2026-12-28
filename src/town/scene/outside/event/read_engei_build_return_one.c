#include "script_symbols.h"
#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"


/* Returns 1; the flag F_engei_build that it reads is not used. */
s32 read_engei_build_return_one(void) {
    get_script_flag_mask(F_engei_build);
    return 1;
}
