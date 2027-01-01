#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene.h"

/* In mode 10, attach the pair of home spawns for the current house rank and return zero. Otherwise return one. */
s32 store_choice_value_pair_in_mode_ten(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == HOME_EVENT_NIKO_STEP) {
        set->choices.rows[index].spawn_entries = fill_home_pair_slot_spawn_offsets();
        return 0;
    }
    return 1;
}
