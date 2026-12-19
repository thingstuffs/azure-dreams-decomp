#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"
#include "dungeon/system/resource.h"

/* Sum the sizes of the first entry_count cache entries. */
s32 sum_resource_bytes(s32 entry_count) {
    s32 sum;
    s32 entry_index;

    sum = 0;
    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        sum += resource_cache_records[entry_index].size;
    }
    return sum;
}
