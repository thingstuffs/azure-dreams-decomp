#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Return whether get_scene_script_flag_mask reports zero for 0x11FA. */
s32 is_nico_kenkatyu_clear(void) {
    return get_script_flag_mask(Fp_niko_kenkatyu) == 0;
}
