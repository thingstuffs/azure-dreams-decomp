#include "town/scene/event_lookup_data.h"
#include "town/scene/flags/low_id_required_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"


/* Returns a direct lookup result or a table entry, with a special case for type 0xB. */
void *select_response_with_low_id_override(struct TownObjectSet *context, s32 unused, s32 entry_type)
{
    void *result;
    ScenePositionEntry *entry_table;

    result = get_special_data_for_low_value_id(entry_type);
    if (result != 0) {
        return result;
    }

    entry_table = nico_house_low_id_override_entries;
    result = apply_entry_position(entry_table, nico_house_low_id_required_flags, context, entry_type);
    if ((entry_type == 0xB) && (resolve_entry_flag(entry_table, context, 0xB) != 0)) {
        return nico_house_low_id_entry_11_override_response;
    }
    return result;
}
