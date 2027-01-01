#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "town/scene/flags.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Save the choice. If the request flag is clear, set F_sbs07_pad26. In that case, also clear F_sbs07_pad29
 * when the counter is zero. Return 1 if pad29 is set or Fp_pool_open is clear, otherwise 0. */
s32 update_scene_action_flags(SceneObjectSet *row, s32 entry_index) {
    set_global_entry_pair(row, entry_index);
    if (get_script_flag_mask(scene_request_flag_id) == 0) {
        set_script_flag_bit(F_sbs07_pad26);
        if (town_scene_root->event_data[town_scene_root->entry_index].status.library_responses_left == 0) {
            clear_script_flag_bit(F_sbs07_pad29);
        }
    }
    if (get_script_flag_mask(F_sbs07_pad29) != 0) {
        return 1;
    }
    return get_script_flag_mask(Fp_pool_open) == 0;
}
