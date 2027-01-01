#include "shared/town_person_ids.h"
#include "town/data.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/variant_45_data.h"

/* Aunt and Uncle get special replies when their repeat flag is set. Otherwise use the person's table entry. */
u8 *select_response_with_aunt_and_uncle_overrides(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *entry;

    entry = update_entry_flags_and_get_response(grandpa_house_kind_override_response_entries,
                                                grandpa_house_required_entry_flags, set, person_id);
    if (person_id == TOWN_PERSON_AUNT &&
        resolve_entry_flag(grandpa_house_kind_override_response_entries, set, TOWN_PERSON_AUNT) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (person_id == TOWN_PERSON_UNCLE &&
        resolve_entry_flag(grandpa_house_kind_override_response_entries, set, TOWN_PERSON_UNCLE) != 0) {
        return grandpa_house_kind_46_override_response;
    }
    return entry;
}
