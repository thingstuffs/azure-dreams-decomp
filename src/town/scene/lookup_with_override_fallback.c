#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"

/* Return the lookup result, or the fallback when the override check succeeds. */
s32 *lookup_with_override_fallback(SceneObjectSet *set, s32 unused, s32 selection) {
    s32 *result;

    result = apply_entry_position(&scene_override_fallback_response_entries, active_scene_dispatch_context, set, selection);
    if (resolve_entry_flag(&scene_override_fallback_response_entries, set, selection) != 0) {
        result = &scene_override_fallback_response;
    }
    return result;
}
