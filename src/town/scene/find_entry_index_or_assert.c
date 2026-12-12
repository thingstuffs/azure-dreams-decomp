#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "common.h"
#include "town/scene.h"

#include "town/scene/position_entry.h"

extern char scene_entry_lookup_assert_format[];
extern char scene_entry_lookup_assert_filename[];

/* Return the index of the matching key, or assert and terminate if absent. */
s32 find_entry_index_or_assert(ScenePositionEntry *entries, s32 key)
{
    ScenePositionEntry *entry;
    s32 index;

    index = 0;
    if (entries[0].result != 0) {
        entry = entries;
        while (entry->result != 0) {
            if (entry->id == key) {
                break;
            }
            entry++;
            index++;
        }

        if (entries[index].result != 0) {
            return index;
        }
    }

    town_scene_root->services->callback_168(scene_entry_lookup_assert_format, scene_entry_lookup_assert_filename, 39);
    town_scene_root->services->callback_174(1);
    return index;
}
