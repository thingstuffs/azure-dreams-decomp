#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Dispatch an object's indexed entry to the shared handler. */
s32 forward_scene_entry_index_b(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
