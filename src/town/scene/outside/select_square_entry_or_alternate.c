#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "shared/object_node.h"

/* Update the entry's flags even when the following flag test selects the alternate reply. */
u8 *select_square_entry_or_alternate(SceneObjectSet *set, s32 unused, s32 selection) {
    ScenePositionEntry *records = town_map_square_entry_response_entries;
    u8 *result;
    u8 *selected;
    result = update_entry_flags_and_get_response(records, scene_dispatch_required_flags, set, selection);
    if (resolve_entry_second_flag(records, set, selection) == 0) {
        selected = result;
    } else {
        selected = town_map_square_alternate_response;
    }
    return selected;
}
