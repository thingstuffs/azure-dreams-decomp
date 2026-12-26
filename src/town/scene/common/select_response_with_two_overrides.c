#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "town/scene/flags/variant_45_data.h"
#include "town/scene/flags/variant_responses.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "modules/town_ovl_64f118.h"
#include "town/scene/entry_flag_queries.h"

/* Looks up an entry and substitutes special results for codes 0x2D and 0x2F. */
void *select_response_with_two_overrides(SceneObjectSet *set, s32 unused_1, s32 person_id, s32 unused_3) {
    void *lookup_data;
    void *result;

    lookup_data = &grandpa_house_two_override_response_entries;

    result = apply_entry_position(lookup_data, grandpa_house_required_entry_flags, set, person_id);
    if (person_id == TOWN_PERSON_AUNT) {
        if (resolve_entry_flag(lookup_data, set, TOWN_PERSON_AUNT) != 0) {
            return grandpa_variant_45_flag_response;
        }
    }
    if (person_id == TOWN_PERSON_GRANDPA) {
        if (resolve_entry_flag(&grandpa_house_two_override_response_entries, set, TOWN_PERSON_GRANDPA) != 0) {
            return grandpa_variant_47_flag_response;
        }
    }
    return result;
}
