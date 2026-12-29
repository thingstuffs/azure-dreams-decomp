#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/flags/low_id_required_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"


/* Prefer the high-anchor reply. Otherwise look up the speaker and use Nico's override if his repeat flag is set. */
u8 *select_nico_house_response_with_nico_override(struct SceneObjectSet *set, s32 unused, s32 person_id)
{
    void *result;
    ScenePositionEntry *entry_table;

    result = get_nico_house_response_for_high_anchor(person_id);
    if (result != 0) {
        return result;
    }

    entry_table = nico_house_low_id_override_entries;
    result = update_entry_flags_and_get_response(entry_table, nico_house_low_id_required_flags, set, person_id);
    if ((person_id == TOWN_PERSON_NICO) && (resolve_entry_flag(entry_table, set, TOWN_PERSON_NICO) != 0)) {
        return nico_house_low_id_entry_11_override_response;
    }
    return result;
}
