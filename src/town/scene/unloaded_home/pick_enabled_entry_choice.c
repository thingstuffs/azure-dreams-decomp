#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"

/* Selects a value with a fallback and stores its converted result in the town entry. */
s32 pick_enabled_entry_choice(SceneObjectSet *set, s32 entry_index) {
    s32 selected_value;
    TownSpawnEntry *entry_value;

    scene_update_state = 2;
    if (count_enabled_town_entries() == 0) {
        return 1;
    }

    selected_value = find_first_enabled_paired_entry();
    if (selected_value == 0) {
        selected_value = select_next_eligible_wrapped_entry();
    }

    entry_value = set_choice_callback_id_by_index(selected_value);
    scene_choice_index = selected_value;
    set->choices.rows[entry_index].spawn_entries = entry_value;
    return 0;
}
