#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"


/* If F_sbs01_pad17 is clear, sets it and F_sbs01_pad12. */
void mark_sbs01_pad12_once(void) {
    if (get_script_flag_mask(F_sbs01_pad17) == 0) {
        set_script_flag_bit(F_sbs01_pad17);
        set_script_flag_bit(F_sbs01_pad12);
    }
}
