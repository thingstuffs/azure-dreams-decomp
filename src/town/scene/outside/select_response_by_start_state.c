#include "shared/town_person_ids.h"
#include "town/data.h"
#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"


// Dispatches a value and code with state-selected data, setting the state for codes other than 0x2D.
void *select_response_by_start_state(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *selectedData;

    if (scene_dispatch_started != 0) {
        selectedData = town_map_started_dispatch_response_entries;
    } else {
        selectedData = town_map_initial_dispatch_response_entries;
    }
    if (person_id != TOWN_PERSON_AUNT) {
        scene_dispatch_started = 1;
    }
    return apply_entry_position(selectedData, scene_dispatch_context, set, person_id);
}
