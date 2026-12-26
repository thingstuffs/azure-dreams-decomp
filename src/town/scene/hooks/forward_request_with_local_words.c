#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

#include "town/scene/hooks/position_pair_data.h"

/* Pass a local copy of the word template and fixed data to the handler. */
void *dispatch_scene_request_with_local_words(SceneObjectSet *request, s32 unused, s32 selection) {
    ScenePositionPair local_copy = scene_pair_position_entries;

    return apply_entry_position(local_copy.entries, scene_pair_dispatch_context, request, selection);
}
