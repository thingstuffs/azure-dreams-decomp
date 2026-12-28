#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

#include "town/scene/hooks/position_pair_data.h"

/* Pass a local copy of the word template and fixed data to the handler. */
void *get_response_from_local_entry_pair(SceneObjectSet *request, s32 unused, s32 selection) {
    ScenePositionPair local_copy = scene_pair_position_entries;

    return update_entry_flags_and_get_response(local_copy.entries, scene_pair_required_flags, request, selection);
}
