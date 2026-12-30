#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/entry_requests.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/hooks.h"


/* Call the shared handler with the two fixed tables and supplied values. */
u8 *dispatch_scene_alt_tables(SceneObjectSet *request, s32 unused, s32 selection)
{
    return func_800182E4(scene_state_dispatch_entries, scene_state_required_flags, request, selection);
}
