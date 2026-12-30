#include "town/scene/library_scene_data.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "shared/record_ptrs.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/flags.h"

#include "town/data.h"

/* Update the entry's flags and return a library response picked by the entry's countdown, rolled anew from 0 to 2
 * while its flags are clear. */
u8 *select_library_response_by_random_countdown(SceneObjectSet *set, s32 unused, s32 entry_key) {
    update_script_flags_by_key(library_active_entry_response_entries, set, entry_key);
    if (get_script_flag_mask(scene_request_flag_id) == 0 &&
        resolve_entry_flag(library_active_entry_response_entries, set, entry_key) == 0) {
        town_scene_root->event_data[town_scene_root->entry_index].status.countdown =
            town_scene_root->services->rand_sn(3);
        decrement_entry_counter_if_flag();
    }
    return update_entry_flags_and_get_response(
        &library_active_entry_response_entries[town_scene_root->event_data[town_scene_root->entry_index]
                                                   .status.countdown],
        library_required_entry_flags, set, entry_key);
}
