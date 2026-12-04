#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Forward an object and its entry index to process_checked_entry. */
void forward_scene_entry_index_a(TownObjectSet *object, s32 entry_index) {
    process_checked_entry(object, entry_index);
}
