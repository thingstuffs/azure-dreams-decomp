#include "shared/town_event_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"



extern M2C_UNK D_8001F0D8;
extern M2C_UNK D_8001F18C;


/* Store the state-selected pointer in the indexed entry. */
s32 store_state_selected_entry_pointer(TownObjectSet *set, s32 entry_index) {
    s32 *state_pointers[2];

    state_pointers[0] = &D_8001F0D8;
    state_pointers[1] = &D_8001F18C;
    set->choices[entry_index].value = state_pointers[town_event_state->dispatchState];
    return 0;
}
