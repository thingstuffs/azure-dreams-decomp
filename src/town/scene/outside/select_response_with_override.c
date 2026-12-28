#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/data.h"
#include "town/scene/map_entry_responses.h"

/* Process the selected entry and return its result or the override pointer. */
void *select_response_with_override(struct SceneObjectSet *set, s32 unused, s32 entry_id) {
    void *entry_result;

    entry_result = update_entry_flags_and_get_response(&town_map_override_response_entries, active_scene_dispatch_required_flags, set, entry_id);
    return resolve_entry_flag(&town_map_override_response_entries, set, entry_id) != 0
        ? &town_map_square_flag_override_response
    : entry_result;
}
