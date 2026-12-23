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

/* Refresh the active entry value and apply its corresponding table record. */
void *refresh_scene_active_entry(TownObjectSet *set, s32 unused, s32 entry_key)
{
    apply_entry_keyed_values(library_active_entry_response_entries, set, entry_key);
    if (get_script_flag_mask(scene_request_flag_id) == 0 &&
        resolve_entry_flag(library_active_entry_response_entries, set, entry_key) == 0) {
        town_scene_root->event_data[town_scene_root->entry_index].status.countdown = town_scene_root->services->rand_sn(3);
        decrement_entry_counter_if_flag();
    }
    return apply_entry_position(
        &library_active_entry_response_entries[town_scene_root->event_data[town_scene_root->entry_index].status.countdown],
        &library_lookup_context, set, entry_key);
}
