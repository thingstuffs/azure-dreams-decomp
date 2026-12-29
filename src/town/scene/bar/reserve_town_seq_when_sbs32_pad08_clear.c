#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/dialogue.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/service.h"


/* Scene step: set F_sbs32_pad34; return 1 if F_sbs32_pad08 is set, else reserve a town sound and stream 14 and return
 * 0. */
s32 reserve_town_seq_when_sbs32_pad08_clear(void) {
    s32 result;

    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad08) == 0) {
        reserve_no_town_sound_command();
        town_scene_root->services->town_seq_reserve(0xE, 0x200);
        result = 0;
    } else {
        result = 1;
    }
    return result;
}
