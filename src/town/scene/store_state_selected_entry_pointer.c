#include "shared/town_event_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"



extern M2C_UNK town_choice_dispatch_zero_value;
extern M2C_UNK town_choice_dispatch_one_value;


/* Store the state-selected pointer in the indexed entry. */
s32 store_state_selected_entry_pointer(TownObjectSet *set, s32 entry_index) {
    s32 *state_pointers[2];

    state_pointers[0] = &town_choice_dispatch_zero_value;
    state_pointers[1] = &town_choice_dispatch_one_value;
    set->choices[entry_index].value = state_pointers[town_event_state->dispatchState];
    return 0;
}
