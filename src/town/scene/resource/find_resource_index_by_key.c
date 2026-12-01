#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"


// Finds a town entry by its three key fields, returning the end index with its high bit set if absent.
s32 find_resource_index_by_key(s32 targetField0, s32 targetField1, s32 targetField2) {
    s32 entryIndex;

    for (entryIndex = 0; resource_cache_records[entryIndex].group != -1; entryIndex++) {
        if (targetField0 == resource_cache_records[entryIndex].kind &&
            targetField1 == resource_cache_records[entryIndex].group &&
            targetField2 == resource_cache_records[entryIndex].id) {
            return entryIndex;
        }
    }
    return entryIndex - 0x80000000;
}
