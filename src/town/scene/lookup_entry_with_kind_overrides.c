#include "town/data.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/variant_45_data.h"


/* Look up the entry for (key, kind); kinds 0x2D and 0x2E have override records when func_80017A54 accepts them. */
void *lookup_scene_entry_with_kind_overrides(TownObjectSet *key, s32 unused, s32 kind) {
    void *entry;

    entry = apply_entry_position(grandpa_house_kind_override_response_entries, grandpa_house_required_entry_flags, key, kind);
    if (kind == 0x2D && resolve_entry_flag(grandpa_house_kind_override_response_entries, key, 0x2D) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (kind == 0x2E && resolve_entry_flag(grandpa_house_kind_override_response_entries, key, 0x2E) != 0) {
        return grandpa_house_kind_46_override_response;
    }
    return entry;
}
