#include "shared/town_person_ids.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/data.h"

/* This overlay's placed copies of update_entry_flags_and_get_response (0x80016D10) and
 * resolve_entry_flag (0x80016C58).  Their names bind to the home copies, not
 * these placements, so the calls keep the addresses. */

/* Codes 50 and 21 select special records when the local entry check succeeds. */
void *lookup_race_track_entry(SceneObjectSet *set, s32 unused, s32 person_id)
{
    void *lookup_data;
    void *result;

    lookup_data = keima_entries;
    result = update_entry_flags_and_get_response(lookup_data, keima_flag_conditions, set, person_id);
    if (person_id == TOWN_PERSON_KIKKA) {
        if (resolve_entry_flag(lookup_data, set, TOWN_PERSON_KIKKA) != 0) {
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
