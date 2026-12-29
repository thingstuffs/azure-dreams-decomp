#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"

/* If any entry is enabled, prefer the first one not yet selected, then try the wrapping order. Save the index and
 * attach the updated spawn list. */
s32 pick_enabled_entry_choice(SceneObjectSet *set, s32 entry_index) {
    s32 entry_id;
    TownSpawnEntry *spawn_entries;

    scene_update_state = HOME_UPDATE_MARK_CHOICE;
    if (count_enabled_town_entries() == 0) {
        return 1;
    }

    entry_id = find_first_enabled_paired_entry();
    if (entry_id == 0) {
        entry_id = select_next_eligible_wrapped_entry();
    }

    spawn_entries = set_choice_callback_id_by_index(entry_id);
    scene_choice_index = entry_id;
    set->choices.rows[entry_index].spawn_entries = spawn_entries;
    return 0;
}
