#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/entry_output.h"
#include "town/scene/event.h"
#include "town/scene/object.h"



/* In selection mode five, stores the buffer built for town_event_state->selected_entry in the indexed entry and returns zero. Otherwise returns one. */
s32 store_selected_buffer_if_mode_five(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_SUCCESS) {
        set->choices.rows[index].spawn_entries = build_home_selected_callback_spawns(town_event_state->selected_entry);
        return 0;
    }
    return 1;
}
