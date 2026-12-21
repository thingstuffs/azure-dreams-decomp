#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"
#include "dungeon/system/resource.h"


// Finds a town entry by its three key fields, returning the end index with its high bit set if absent.
s32 find_resource_index_by_key(s32 first_byte, s32 second_byte, s32 halfword_value) {
    s32 entry_index;
    ResourceCacheEntry *entry_table;
    ResourceCacheEntry *entry;

    entry_table = resource_cache_records;
    for (entry_index = 0; entry_table[entry_index].group != -1; entry_index++) {
        entry = &entry_table[entry_index];
        if ((first_byte == entry->kind) && (second_byte == entry->group) && (halfword_value == entry->id)) {
            return entry_index;
        }
    }
    return entry_index - 0x80000000;
}
