#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "common.h"
#include "town/scene.h"

typedef struct Entry {
    s16 key;
    char pad2[2];
    void *value;
} Entry;

extern char scene_entry_lookup_assert_format[];
extern char scene_entry_lookup_assert_filename[];

/* Return the index of the matching key, or assert and terminate if absent. */
s32 find_entry_index_or_assert(Entry *entries, s32 key)
{
    Entry *entry;
    s32 index;

    index = 0;
    if (entries[0].value != 0) {
        entry = entries;
        while (entry->value != 0) {
            if (entry->key == key) {
                break;
            }
            entry++;
            index++;
        }

        if (entries[index].value != 0) {
            return index;
        }
    }

    town_scene_root->services->callback_168(scene_entry_lookup_assert_format, scene_entry_lookup_assert_filename, 39);
    town_scene_root->services->callback_174(1);
    return index;
}
