#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event.h"
#include "town/scene.h"


/* In event state 6, store fill_home_pair_slot_spawn_offsets() in the indexed entry and return 0; otherwise return 1. */
s32 store_value_pair_if_mode_six(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_SUCCESS_EMPTY) {
        set->choices.rows[index].spawn_entries = fill_home_pair_slot_spawn_offsets();
        return 0;
    }
    return 1;
}
