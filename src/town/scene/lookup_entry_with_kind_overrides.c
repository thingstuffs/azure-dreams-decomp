#include "shared/town_person_ids.h"
#include "town/data.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/variant_45_data.h"


/* Look up the entry for (key, kind); kinds 0x2D and 0x2E have override records when func_80017A54 accepts them. */
void *lookup_scene_entry_with_kind_overrides(SceneObjectSet *key, s32 unused, s32 person_id) {
    void *entry;

    entry = apply_entry_position(grandpa_house_kind_override_response_entries, grandpa_house_required_entry_flags, key, person_id);
    if (person_id == TOWN_PERSON_AUNT && resolve_entry_flag(grandpa_house_kind_override_response_entries, key, TOWN_PERSON_AUNT) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (person_id == TOWN_PERSON_UNCLE && resolve_entry_flag(grandpa_house_kind_override_response_entries, key, TOWN_PERSON_UNCLE) != 0) {
        return grandpa_house_kind_46_override_response;
    }
    return entry;
}
