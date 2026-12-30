#include "common.h"
#include "town/scene.h"

/* Find a matching key in paired entries or return the terminating entry. */
PackedResourceEntry *find_resource_by_packed_key(PackedResourceEntry *entries, s32 key) {
    PackedResourceEntry *entry;

    entry = entries;
    while (entry->descriptor != NULL && entry->packed_key != key) {
        entry++;
    }
    return entry;
}
