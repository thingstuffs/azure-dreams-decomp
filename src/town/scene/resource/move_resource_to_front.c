#include "common.h"
#include "shared/resident_resources.h"
#include "engine/resource.h"
#include "sdk/memory.h"

#include "town/scene/resource.h"
#include "dungeon/system/resource.h"

extern void shift_resource_entries_and_data(s32, s32);

/* Move the selected entry and its data to the first slot. */
void move_resource_to_front(s32 entry_index) {
    ResourceCacheEntry *entries;
    ResourceCacheEntry *entry;
    TownResourceContext *state;
    s32 saved_field_0;
    s32 saved_field_1;
    s32 saved_field_2;
    s32 data_size;
    void *scratch_buffer;

    entries = resource_cache_records;
    entry = &entries[entry_index];
    saved_field_0 = entry->kind;
    saved_field_1 = entry->group;
    saved_field_2 = entry->id;
    data_size = entry->size;
    scratch_buffer = alloc_gpu_scratch_ring(0x8000);
    memcpy(scratch_buffer, town_resource_context.cache_buffer + sum_resource_bytes(entry_index), data_size);
    shift_resource_entries_and_data(entry_index, data_size);
    state = &town_resource_context;
    memcpy(state->cache_buffer, scratch_buffer, data_size);
    resource_cache_records[0].kind = saved_field_0;
    entries->group = saved_field_1;
    entries->id = saved_field_2;
    entries->size = data_size;
}
