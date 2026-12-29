#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"

#include "town/data.h"

/* Saves the theater choice, sets F_sbs11_pad26, and clears F_sbs11_pad25 if both the set's flag and the action flag
 * are set, else sets it. */
s32 store_pair_and_test_entry_flags(SceneObjectSet *set, s32 entry_index) {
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
        set_script_flag_bit(F_sbs11_pad25);
    }
    set_script_flag_bit(F_sbs11_pad26);
    return status;
}
