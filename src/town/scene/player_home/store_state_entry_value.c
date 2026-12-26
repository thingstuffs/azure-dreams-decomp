#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"

s32 store_state_1_entry_value(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode != 1) {
        return 1;
    }
    set->choices.rows[index].value =
        prepare_stored_value_pair();
    return 0;
}
