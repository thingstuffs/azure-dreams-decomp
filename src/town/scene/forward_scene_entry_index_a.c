#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Forward an object and its entry index to process_checked_entry. */
s32 forward_scene_entry_index_a(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
