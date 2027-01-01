#include "script_symbols.h"
#include "town/scene.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/player/state.h"

/* Returns 1 once, when F_veldil_dungeon_deatta first sets F_sbs22_pad35; F_veld_kill sets that flag without it. */
s32 check_veldil_meeting_once(struct SceneObjectSet *unused_object, s32 unused_check_value) {
    if (get_script_flag_mask(F_sbs22_pad35) != 0) {
        return 0;
    }
    if (get_script_flag_mask(F_veld_kill) != 0) {
        set_script_flag_bit(F_sbs22_pad35);
        return 0;
    }
    if (get_script_flag_mask(F_veldil_dungeon_deatta) != 0) {
        set_script_flag_bit(F_sbs22_pad35);
        return 1;
    }
    return 0;
}
