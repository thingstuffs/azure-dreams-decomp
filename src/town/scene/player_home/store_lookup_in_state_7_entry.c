#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* In selection mode 7 attach the spawn list for the saved entry to this choice and return 0. Otherwise return 1. */
s32 store_lookup_in_state_7_entry(SceneObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_FAILED) {
        set->choices.rows[entry_index].spawn_entries = prepare_selected_entry_buffer_b(town_event_state->saved_entry);
        return 0;
    }
    return 1;
}
