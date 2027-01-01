#include "shared/town_person_ids.h"
#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Use the table for the prior dispatch state. Orchid, Sung and Ming mark dispatch started for later calls. Pop uses
 * Ftt_pad82 instead of the table. */
u8 *select_response_by_scene_started(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    ScenePositionEntry *active_table;
    u8 *response;

    if (scene_dispatch_started != 0) {
        active_table = scene_started_dispatch_responses;
    } else {
        active_table = scene_pre_dispatch_responses;
    }
    if (person_id >= TOWN_PERSON_ORCHID && person_id <= TOWN_PERSON_MING) {
        scene_dispatch_started = 1;
    }
    if (person_id != TOWN_PERSON_POP) {
        response =
            update_entry_flags_and_get_response(active_table, active_scene_dispatch_required_flags, set, person_id);
    } else {
        response = select_data_for_pad82_flag(set, entry_index, TOWN_PERSON_POP);
    }
    return response;
}
