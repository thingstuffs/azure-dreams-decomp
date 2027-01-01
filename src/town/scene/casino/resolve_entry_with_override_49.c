#include "shared/town_person_ids.h"
#include "town/scene/position_entries.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/casino_scene_data.h"

/* Update the casino entry flags and get the speaker's reply. Use Bet's alternate reply if Bet's repeat flag is set. */
u8 *resolve_entry_with_override_49(SceneObjectSet *set, s32 unused, s32 person_id) {
    ScenePositionEntry *entries = casino_room_response_entries;
    void *result = update_entry_flags_and_get_response(entries, casino_room_required_entry_flags, set, person_id);

    if (person_id == TOWN_PERSON_BET && resolve_entry_flag(entries, set, TOWN_PERSON_BET)) {
        return casino_room_selection_49_override_response;
    }
    return result;
}
