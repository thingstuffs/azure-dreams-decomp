#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"





/* Point the row's value at the choice variable for event dispatch state 0 or 1 and return 0. */
s32 store_state_selected_entry_pointer(SceneObjectSet *set, s32 entry_index) {
    s32 *state_pointers[2];

    state_pointers[0] = &town_choice_dispatch_zero_value;
    state_pointers[1] = &town_choice_dispatch_one_value;
    set->choices.rows[entry_index].spawn_entries = state_pointers[town_event_state->dispatchState];
    return 0;
}
