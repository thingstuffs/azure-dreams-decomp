#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "common.h"
#include "town/scene.h"

#include "town/scene/position_entry.h"
#include "town/scene/entry_lookup_diagnostics.h"

/* Return the index of the matching key, or assert and terminate if absent. */
s32 find_entry_index_or_assert(ScenePositionEntry *entries, s32 key) {
    ScenePositionEntry *entry;
    s32 index;

    index = 0;
    if (entries[0].response != NULL) {
        entry = entries;
        while (entry->response != NULL) {
            if (entry->response_key == key) {
                break;
            }
            entry++;
            index++;
        }

        if (entries[index].response != NULL) {
            return index;
        }
    }

    town_scene_root->services->assert_printf(scene_entry_lookup_assert_format, scene_entry_lookup_assert_filename, 39);
    town_scene_root->services->assert_exit(1);
    return index;
}
