#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* Stores the lookup result in the selected entry when the current record has code 7. */
s32 store_lookup_in_state_7_entry(SceneObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == 7) {
        set->choices.rows[entry_index].spawn_entries = func_8001A6D0(town_event_state->saved_entry);
        return 0;
    }
    return 1;
}
