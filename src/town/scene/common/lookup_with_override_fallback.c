#include "common.h"
#include "shared/town_dispatch_object.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"

/* Return the speaker's scene response, or scene_override_fallback_response once the entry's flag is set. */
u8 *select_response_with_override_fallback(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    result = update_entry_flags_and_get_response(scene_override_fallback_response_entries,
                                                 active_scene_dispatch_required_flags, set, selection);
    if (resolve_entry_flag(scene_override_fallback_response_entries, set, selection) != 0) {
        result = scene_override_fallback_response;
    }
    return result;
}
