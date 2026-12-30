#include "script_symbols.h"
#include "town/scene/hooks/outing_state_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town/player/state.h"

#include "town/scene/hooks.h"

/* Sets or clears four Vivian outing flags by akichi_vivian_chk, F_sbs48_pad06 by event_fountain_chk, and
 * F_sbs48_pad07 while the deepest floor is under 5 or Ftt_fkoya_isaku_scene01_ok is set. */
#include "modules/town_ovl_4d9100.h"

void init_sbs48_scene_flags(void) {
    s32 state;
    s32 slot;

    state = town_scene_root->services->akichi_vivian_chk(0);
    for (slot = 0; slot < 4; slot++) {
        if (state == vivian_outing_state_match_values[slot]) {
            set_script_flag_bit(vivian_outing_state_script_flags[slot]);
        } else {
            clear_script_flag_bit(vivian_outing_state_script_flags[slot]);
        }
    }
    if (town_scene_root->services->event_fountain_chk(0) != 5) {
        set_script_flag_bit(F_sbs48_pad06);
    } else {
        clear_script_flag_bit(F_sbs48_pad06);
    }
    if ((get_deepest_floor() < 5) ||
        ((get_deepest_floor() >= 5) && (get_script_flag_mask(Ftt_fkoya_isaku_scene01_ok) != 0))) {
        set_script_flag_bit(F_sbs48_pad07);
    } else {
        clear_script_flag_bit(F_sbs48_pad07);
    }
}
