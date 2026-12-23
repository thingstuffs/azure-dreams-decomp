#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene.h"

#include "town/scene/resource.h"
#include "dungeon/system/resource.h"


/* Shifts town entries up one slot and relocates their associated data by the given offset. */
void shift_resource_entries_and_data(s32 count, s32 data_offset) {
    s32 size;
    u8 *entry_data;

    for (; count != 0; count--) {
        resource_cache_records[count].kind = resource_cache_records[count - 1].kind;
        resource_cache_records[count].group = resource_cache_records[count - 1].group;
        resource_cache_records[count].id = resource_cache_records[count - 1].id;
        size = resource_cache_records[count].size = resource_cache_records[count - 1].size;
        entry_data = town_resource_context.cache_buffer + sum_resource_bytes(count - 1);
        copy_words_backward_from_offset(entry_data + data_offset, entry_data, size);
    }
}
