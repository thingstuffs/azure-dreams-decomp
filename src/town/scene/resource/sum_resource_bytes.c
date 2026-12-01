#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"

/* Sum the sizes of the first entry_count cache entries. */
s32 sum_resource_bytes(s32 entry_count) {
    s32 sum;
    s32 i;

    sum = 0;
    for (i = 0; i < entry_count; i++) {
        sum += resource_cache_records[i].size;
    }
    return sum;
}
