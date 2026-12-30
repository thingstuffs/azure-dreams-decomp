#include "common.h"
#include "town/scene/dispatch.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

/* Dispatch the first and third arguments using the fixed data tables. */
u8 *dispatch_first(SceneObjectSet *dispatch_value, s32 unused, s32 dispatch_option) {
    return update_entry_flags_and_get_response(scene_dispatch_first_response_entries, scene_dispatch_required_flags,
                                               dispatch_value, dispatch_option);
}
