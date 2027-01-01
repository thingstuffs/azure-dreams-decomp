#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"

/* In selection mode 1 attach the home spawn list built with no selection and return 0. Otherwise return 1. */
s32 store_home_spawns_without_selection(SceneObjectSet *set, s32 record_index) {
    if (town_event_state->selection_mode == HOME_EVENT_NO_SELECTION) {
        set->choices.rows[record_index].spawn_entries = build_home_spawn_list_by_flags(0);
        return 0;
    }
    return 1;
}
