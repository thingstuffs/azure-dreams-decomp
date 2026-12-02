#include "common.h"
#include "shared/town_dispatch_object.h"
#include "m2c_compat.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"

extern ScenePositionEntry scene_override_fallback_response_entries;
extern M2C_UNK scene_override_fallback_response;

/* Return the lookup result, or the fallback when the override check succeeds. */
s32 *lookup_with_override_fallback(TownObjectSet *key, s32 unused, s32 context) {
    s32 *result;

    result = apply_entry_position(&scene_override_fallback_response_entries, active_scene_dispatch_context, key, context);
    if (resolve_entry_flag(&scene_override_fallback_response_entries, key, context) != 0) {
        result = &scene_override_fallback_response;
    }
    return result;
}
