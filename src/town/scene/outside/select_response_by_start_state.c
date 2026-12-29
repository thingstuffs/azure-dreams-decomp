#include "shared/town_person_ids.h"
#include "town/data.h"
#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"


// Returns the person's response from the initial or started table; anyone but the aunt switches later calls to the
// started one.
void *select_response_by_start_state(SceneObjectSet *set, s32 unused, s32 person_id) {
    ScenePositionEntry *response_entries;

    if (scene_dispatch_started != 0) {
        response_entries = town_map_started_dispatch_response_entries;
    } else {
        response_entries = town_map_initial_dispatch_response_entries;
    }
    if (person_id != TOWN_PERSON_AUNT) {
        scene_dispatch_started = 1;
    }
    return update_entry_flags_and_get_response(response_entries, scene_dispatch_required_flags, set, person_id);
}
