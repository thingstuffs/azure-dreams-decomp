#include "town/scene/record_queries.h"
#include "town/scene/flags/variant_responses.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "town/scene/entry_flag_queries.h"
extern u8 D_8001ABCC[];

/* Looks up an entry, substituting fixed data for matching IDs 45 through 47. */
s32 select_response_with_three_overrides(TownObjectSet *lookup_key, s32 unused, s32 entry_id)
{
    s32 result;

    result = apply_entry_position(grandpa_house_three_override_response_entries, grandpa_house_required_entry_flags, lookup_key, entry_id);

    if (entry_id == 45 && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, 45)) {
        return (s32)D_80019AB6;
    }
    if (entry_id == 46 && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, 46)) {
        return (s32)D_8001ABCC;
    }
    if (entry_id == 47 && resolve_entry_flag(grandpa_house_three_override_response_entries, lookup_key, 47)) {
        return (s32)grandpa_variant_47_flag_response;
    }
    return result;
}
