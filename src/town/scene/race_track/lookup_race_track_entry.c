#include "shared/town_person_ids.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/data.h"

/* Codes 50 and 21 select special records when the local entry check succeeds. */
u8 *select_race_track_response(SceneObjectSet *set, s32 unused, s32 person_id) {
    ScenePositionEntry *response_entries;
    void *result;

    response_entries = keima_entries;
    result = update_entry_flags_and_get_response(response_entries, keima_flag_conditions, set, person_id);
    if (person_id == TOWN_PERSON_KIKKA) {
        if (resolve_entry_flag(response_entries, set, TOWN_PERSON_KIKKA) != 0) {
            return race_track_entry_50_override_response;
        }
    }
    if (person_id == TOWN_PERSON_SILVER) {
        if (resolve_entry_flag(keima_entries, set, TOWN_PERSON_SILVER) != 0) {
            return race_track_entry_21_override_response;
        }
    }
    return result;
}
