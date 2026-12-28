#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Copies the state of F_sbs11_pad32 into F_sbs11_pad33 and returns it. */
s32 mirror_sbs11_pad32_flag(void) {
    if (get_script_flag_mask(F_sbs11_pad32) != 0) {
        set_script_flag_bit(F_sbs11_pad33);
        return 1;
    }

    clear_script_flag_bit(F_sbs11_pad33);
    return 0;
}
