#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"

s32 store_state_1_entry_value(TownObjectSet *object, s32 index) {
    TownObjectSet *saved_object;
    s32 saved_index;

    if (town_event_state->selection_mode != 1) {
        return 1;
    }
                    /* object and index are copied into locals before the call, to match the original. */
    saved_object = object;
    saved_index = index;
    saved_object->choices[saved_index].value =
        prepare_stored_value_pair();
    return 0;
}
