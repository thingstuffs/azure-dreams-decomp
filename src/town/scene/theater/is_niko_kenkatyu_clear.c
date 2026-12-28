#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


s32 is_nico_kenkatyu_clear(void) {
    return get_script_flag_mask(Fp_niko_kenkatyu) == 0;
}
