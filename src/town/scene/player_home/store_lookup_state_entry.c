#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* In selection mode 9 attach the spawn list from func_8001A7E8 to this choice and return 0. Otherwise return 1. */
s32 store_lookup_in_state_9_entry(SceneObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == HOME_EVENT_NIKO_MORNING) {
        set->choices.rows[entry_index].spawn_entries = func_8001A7E8();
        return 0;
    }
    return 1;
}
