#include "town/scene/record_queries.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "shared/object_node.h"

/* Update the selected entry's flags, then use the fallback reply if the repeat flag is set. */
u8 *select_square_entry_or_fallback(SceneObjectSet *set, s32 unused, s32 selection) {
    ScenePositionEntry *records = town_map_square_fallback_response_entries;
    u8 *result;
    u8 *selected;
    result = update_entry_flags_and_get_response(records, scene_dispatch_required_flags, set, selection);
    if (resolve_entry_flag(records, set, selection) == 0) {
        selected = result;
    } else {
        selected = town_map_square_fallback_response;
    }
    return selected;
}
