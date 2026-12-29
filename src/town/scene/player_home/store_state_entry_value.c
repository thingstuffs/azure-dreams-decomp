#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"

s32 store_state_1_entry_value(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode != HOME_EVENT_NO_SELECTION) {
        return 1;
    }
    set->choices.rows[index].spawn_entries =
        fill_home_pair_slot_spawn_offsets();
    return 0;
}
