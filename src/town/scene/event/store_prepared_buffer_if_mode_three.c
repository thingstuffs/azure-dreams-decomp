#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event.h"
#include "town/scene/object.h"


extern s32 *prepare_selected_entry_buffer(s32 entryIndex);

/* In selection mode three, stores the buffer prepared for town_event_state->saved_entry in the indexed entry and returns zero. Otherwise returns one. */
s32 store_prepared_buffer_if_mode_three(TownObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == 3) {
        set->choices[index].value = prepare_selected_entry_buffer(town_event_state->saved_entry);
        return 0;
    }
    return 1;
}
