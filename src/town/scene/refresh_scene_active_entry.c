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
void *refresh_scene_active_entry(TownObjectSet *update_arg, s32 unused, s32 entry_arg)
{
    TownEntryStatus *entries;
    TownResourceContext *context;
    s8 value_index;
    ScenePositionEntry *value_table = library_active_entry_response_entries;

    apply_entry_keyed_values(value_table, update_arg, entry_arg);
    if (get_script_flag_mask(scene_request_flag_id) == 0) {
        if (resolve_entry_flag(value_table, update_arg, entry_arg) == 0) {
            value_index = town_scene_root->services->rand_sn(3);
            entries = (TownEntryStatus *)town_scene_root->event_data;
            entries[town_scene_root->entry_index].countdown = value_index;
            decrement_entry_counter_if_flag();
        }
    }
    context = town_scene_root;
    return apply_entry_position(
        &library_active_entry_response_entries[((TownEntryStatus *)context->event_data)[context->entry_index].countdown],
        &library_lookup_context,
        update_arg,
        entry_arg);
}
