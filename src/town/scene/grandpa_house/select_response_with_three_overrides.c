#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "town/scene/flags/variant_responses.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "town/scene/entry_flag_queries.h"

/* Looks up an entry, substituting fixed data for matching IDs 45 through 47. */
void *select_response_with_three_overrides(SceneObjectSet *lookup_key, s32 unused, s32 person_id)
{
    void *result;

    result = update_entry_flags_and_get_response(grandpa_house_three_override_response_entries, grandpa_house_required_entry_flags, lookup_key, person_id);

    if (person_id == TOWN_PERSON_AUNT && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, TOWN_PERSON_AUNT)) {
        return grandpa_variant_45_override_response;
    }
    if (person_id == TOWN_PERSON_UNCLE && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, TOWN_PERSON_UNCLE)) {
        return grandpa_variant_46_flag_response;
    }
    if (person_id == TOWN_PERSON_GRANDPA && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, TOWN_PERSON_GRANDPA)) {
        return grandpa_variant_47_flag_response;
    }
    return result;
}
