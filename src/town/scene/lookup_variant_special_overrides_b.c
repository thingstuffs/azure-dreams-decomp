#include "shared/town_person_ids.h"
#include "town/scene/position_entries.h"
#include "town/scene/grandpa_house_entries.h"
#include "town/scene/flags/variant_45_data.h"
#include "town/scene/flags/variant_responses.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"


/* Looks up an entry and applies conditional overrides for IDs 0x2D and 0x2F. */
void *lookup_variant_with_special_overrides(SceneObjectSet *lookup_key, s32 unused, s32 person_id)
{
    void *entry;

    entry = apply_entry_position(grandpa_house_special_override_response_entries, grandpa_house_required_entry_flags, lookup_key, person_id);
    if (person_id == TOWN_PERSON_AUNT && resolve_entry_flag(grandpa_house_special_override_response_entries, lookup_key, TOWN_PERSON_AUNT) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (person_id == TOWN_PERSON_GRANDPA && resolve_entry_flag(grandpa_house_special_override_response_entries, lookup_key, TOWN_PERSON_GRANDPA) != 0) {
        return grandpa_variant_47_flag_response;
    }
    return entry;
}
