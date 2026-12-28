#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"


/* Update the selected object record when the current state is 1. */
s32 store_value_in_state_1_record(SceneObjectSet *set, s32 record_index) {
    if (town_event_state->selection_mode == 1) {
        set->choices.rows[record_index].spawn_entries = build_home_spawn_list_by_flags(0);
        return 0;
    }
    return 1;
}
