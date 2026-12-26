#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Returns whether get_scene_script_flag_mask reports a nonzero result for 0x5BF. */
s32 is_script_flag_5bf_set(void) {
    return get_script_flag_mask(F_sbs11_pad28) != 0;
}
