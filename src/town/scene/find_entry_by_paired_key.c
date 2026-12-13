#include "common.h"
#include "town/scene.h"

/* Find a matching key in paired entries or return the terminating entry. */
TownCdHeaderEntry *find_entry_by_paired_key(TownCdHeaderEntry *entries, s32 key) {
    TownCdHeaderEntry *entry;

    entry = entries;
    while (entry->header_address != 0 && entry->key != key) {
        entry++;
    }
    return entry;
}
