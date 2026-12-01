#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene.h"

typedef struct TownState {
    u8 pad0[0x2C];
    u8 *cache_buffer;
} TownState;

extern TownState town_resource_context;
extern s32 sum_resource_bytes(s32 index);

/* Shifts town entries up one slot and relocates their associated data by the given offset. */
void shift_resource_entries_and_data(s32 count, s32 data_offset) {
    ResourceCacheEntry *entries;
    TownState *state;
    s32 src_index;
    s32 entry_value;
    u8 *entry_data;

    if (count != 0) {
        entries = resource_cache_records;
        state = &town_resource_context;
        do {
            ResourceCacheEntry *dst_entry = (ResourceCacheEntry *)((count << 3) + (unsigned long)entries);
            src_index = count - 1;
            dst_entry->kind = entries[src_index].kind;
            dst_entry->group = entries[src_index].group;
            dst_entry->id = entries[src_index].id;
            entry_value = entries[src_index].size;
            dst_entry->size = entry_value;
            entry_data = state->cache_buffer + sum_resource_bytes(src_index);
            copy_words_backward_from_offset(entry_data + data_offset, entry_data, entry_value);
            count = src_index;
        } while (count != 0);
    }
}
