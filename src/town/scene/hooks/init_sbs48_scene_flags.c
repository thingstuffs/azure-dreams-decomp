#include "script_symbols.h"
#include "town/scene/hooks/outing_state_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town/player/state.h"

#include "town/scene/hooks.h"


/* Refresh the four menu labels plus the two fixed rows from the scene's state query. */
#include "modules/town_ovl_4d9100.h"

void init_sbs48_scene_flags(void) {
    s16 *label_cursor;
    s16 *state_cursor;
    s32 state;
    s32 slot;

    state = town_scene_root->services->callback_330(0);
    slot = 0;
    label_cursor = vivian_outing_state_script_flags;
    state_cursor = vivian_outing_state_match_values;
    do {
        if (state == *state_cursor) {
            set_script_flag_bit(*label_cursor++);
        } else {
            clear_script_flag_bit(*label_cursor++);
        }
        state_cursor += 1;
        slot += 1;
    } while (slot < 4);
    if (town_scene_root->services->callback_334(0) != 5) {
        set_script_flag_bit(F_sbs48_pad06);
    } else {
        clear_script_flag_bit(F_sbs48_pad06);
    }
    if ((get_town_state_count() < 5) || ((get_town_state_count() >= 5) && (get_script_flag_mask(Ftt_fkoya_isaku_scene01_ok) != 0))) {
        set_script_flag_bit(F_sbs48_pad07);
    } else {
        clear_script_flag_bit(F_sbs48_pad07);
    }
}
