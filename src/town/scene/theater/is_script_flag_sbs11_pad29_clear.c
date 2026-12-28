#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"


s32 is_script_flag_sbs11_pad29_clear(void) {
    return get_script_flag_mask(F_sbs11_pad29) == 0;
}
