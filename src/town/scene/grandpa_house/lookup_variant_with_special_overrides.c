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

/* Returns the person's response; the aunt and grandpa get a special one when resolve_entry_flag succeeds for them. */
u8 *select_response_with_special_overrides(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *entry;

    entry = update_entry_flags_and_get_response(grandpa_house_special_override_response_entries,
                                                grandpa_house_required_entry_flags, set, person_id);
    if (person_id == TOWN_PERSON_AUNT &&
        resolve_entry_flag(grandpa_house_special_override_response_entries, set, TOWN_PERSON_AUNT) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (person_id == TOWN_PERSON_GRANDPA &&
        resolve_entry_flag(grandpa_house_special_override_response_entries, set, TOWN_PERSON_GRANDPA) != 0) {
        return grandpa_variant_47_flag_response;
    }
    return entry;
}
