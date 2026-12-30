#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/data.h"
#include "town/scene/map_entry_responses.h"

/* Update the entry's flags, then return the square override if its repeat flag is set or its usual response
 * otherwise. */
u8 *select_response_with_override(struct SceneObjectSet *set, s32 unused, s32 entry_id) {
    u8 *entry_result;

    entry_result = update_entry_flags_and_get_response(town_map_override_response_entries,
                                                       active_scene_dispatch_required_flags, set, entry_id);
    return resolve_entry_flag(town_map_override_response_entries, set, entry_id) != 0
               ? town_map_square_flag_override_response
               : entry_result;
}
