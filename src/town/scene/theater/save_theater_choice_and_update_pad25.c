#include "script_symbols.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


#include "town/data.h"

/* Save the theater choice, then clear F_sbs11_pad25 if the set's flag and the theater action flag are both set, else
 * set it; nonzero if both are. */
s32 save_theater_choice_and_update_pad25(SceneObjectSet *set, s32 entry_index) {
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
    return status;
}
