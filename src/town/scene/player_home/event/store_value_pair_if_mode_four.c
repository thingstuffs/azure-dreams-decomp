#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event.h"
#include "town/scene.h"


/* In event state 4, store prepare_stored_value_pair() in the indexed entry and return 0; otherwise return 1. */
s32 store_value_pair_if_mode_four(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == 4) {
        set->choices.rows[index].value = prepare_stored_value_pair();
        return 0;
    }
    return 1;
}
