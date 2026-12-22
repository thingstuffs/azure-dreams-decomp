#include "town/data.h"
#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"


// Dispatches a value and code with state-selected data, setting the state for codes other than 0x2D.
void *select_response_by_start_state(TownObjectSet *value, s32 unused, s32 code) {
    void *selectedData;

    if (scene_dispatch_started != 0) {
        selectedData = town_map_started_dispatch_response_entries;
    } else {
        selectedData = town_map_initial_dispatch_response_entries;
    }
    if (code != 0x2D) {
        scene_dispatch_started = 1;
    }
    return apply_entry_position(selectedData, scene_dispatch_context, value, code);
}
