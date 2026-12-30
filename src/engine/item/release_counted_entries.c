#include "common.h"
#include "engine/item.h"
#include "engine/resource.h"

/* Flags each non-null entry in the counted array and clears its pointer. */
void release_counted_entries(void **entries, s32 count) {
    s32 index;

    for (index = 0; index < count; index++) {
        if (entries[index] != NULL) {
            flag_object_for_removal(entries[index]);
            entries[index] = NULL;
        }
    }
}
