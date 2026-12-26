#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"





/* Store the state-selected pointer in the indexed entry. */
s32 store_state_selected_entry_pointer(SceneObjectSet *set, s32 entry_index) {
    s32 *state_pointers[2];

    state_pointers[0] = &town_choice_dispatch_zero_value;
    state_pointers[1] = &town_choice_dispatch_one_value;
    set->choices.rows[entry_index].value = state_pointers[town_event_state->dispatchState];
    return 0;
}
