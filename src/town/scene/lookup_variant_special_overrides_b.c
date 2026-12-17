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
void *lookup_variant_with_special_overrides(TownObjectSet *lookup_key, s32 unused, s32 entry_id)
{
    void *entry;

    entry = apply_entry_position(grandpa_house_special_override_response_entries, grandpa_house_required_entry_flags, lookup_key, entry_id);
    if (entry_id == 0x2D && resolve_entry_flag(grandpa_house_special_override_response_entries, lookup_key, 0x2D) != 0) {
        return grandpa_variant_45_flag_response;
    }
    if (entry_id == 0x2F && resolve_entry_flag(grandpa_house_special_override_response_entries, lookup_key, 0x2F) != 0) {
        return grandpa_variant_47_flag_response;
    }
    return entry;
}
