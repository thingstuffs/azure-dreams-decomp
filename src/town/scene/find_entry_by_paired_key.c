#include "common.h"
#include "town/scene.h"

/* Find a matching key in paired entries or return the terminating entry. */
PackedResourceEntry *find_entry_by_paired_key(PackedResourceEntry *entries, s32 key) {
    PackedResourceEntry *entry;

    entry = entries;
    while (entry->descriptor != 0 && entry->packed_key != key) {
        entry++;
    }
    return entry;
}
