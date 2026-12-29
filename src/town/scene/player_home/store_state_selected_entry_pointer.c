#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"





/* Give the choice the spawn entries of the present state. */
s32 store_state_selected_entry_pointer(SceneObjectSet *set, s32 entry_index) {
    TownSpawnEntry *state_pointers[2];

    state_pointers[0] = town_choice_zero_spawn_entries;
    state_pointers[1] = town_choice_one_spawn_entries;
    set->choices.rows[entry_index].spawn_entries = state_pointers[town_event_state->dispatchState];
    return 0;
}
