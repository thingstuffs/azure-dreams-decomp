#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Returns whether get_scene_script_flag_mask reports zero for ID 0x5BF. */
s32 check_scene_flag_5_bf(void) {
    return get_script_flag_mask(F_sbs11_pad28) == 0;
}
