#include "script_symbols.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event.h"


#include "town/data.h"

/* Saves the theater choice; unless its flags are both set, forwards it if Frg_vivian_fine (returns 1), else sets
 * F_sbs11_pad25, pad27 and pad34. */
s32 update_theater_flags_by_vivian_state(SceneObjectSet *set, s32 entry_index) {
    s32 status;

    store_scene_value_pair(set, entry_index);
    if (get_script_flag_mask(set->entry_flag) != 0) {
        status = get_script_flag_mask(theater_action_flag_id[0]);
    } else {
        status = 0;
    }

    if (status != 0) {
        clear_script_flag_bit(F_sbs11_pad25);
    } else {
        if (get_script_flag_mask(Frg_vivian_fine) != 0) {
            forward_stored_pair();
            return 1;
        }
        set_script_flag_bit(F_sbs11_pad25);
        set_script_flag_bit(F_sbs11_pad27);
        set_script_flag_bit(F_sbs11_pad34);
    }
    return status;
}
