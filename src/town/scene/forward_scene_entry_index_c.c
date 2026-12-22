#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Forward the object and entry index to process_checked_entry. */
void forward_scene_entry_index_c(TownObjectSet *set, s32 entry_index) {
    process_checked_entry(set, entry_index);
}
