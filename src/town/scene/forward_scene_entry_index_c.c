#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Forward the object and entry index to process_checked_entry. */
s32 forward_scene_entry_index_c(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
