#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/flags/low_id_required_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"


/* Returns a direct lookup result or a table entry, with a special case for type 0xB. */
void *select_response_with_low_id_override(struct SceneObjectSet *set, s32 unused, s32 person_id)
{
    void *result;
    ScenePositionEntry *entry_table;

    result = get_special_data_for_low_value_id(person_id);
    if (result != 0) {
        return result;
    }

    entry_table = nico_house_low_id_override_entries;
    result = apply_entry_position(entry_table, nico_house_low_id_required_flags, set, person_id);
    if ((person_id == TOWN_PERSON_NICO) && (resolve_entry_flag(entry_table, set, TOWN_PERSON_NICO) != 0)) {
        return nico_house_low_id_entry_11_override_response;
    }
    return result;
}
