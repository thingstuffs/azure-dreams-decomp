/* Packed resource lookup, cache reordering and loading, and object script submission. */
#include "dungeon/system/resource.h"
#include "shared/town_object.h"
#include "dungeon/system.h"
#include "engine/script.h"
#include "town/scene/resource/resource_install_g00520.h"


/* Copies byte_count / 4 words backward, starting at source + byte_count and destination + byte_count. */
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count) {
    s32 *dest_word;
    s32 *src_word;
    s32 word;
    s32 byte_offset;
    s32 words_left;

    byte_offset = byte_count;
    dest_word = (s32 *)(dest_addr + byte_offset);
    src_word = (s32 *)(src_addr + byte_offset);
    words_left = (byte_offset / 4);
    if (words_left > 0) {
        do {
            word = *src_word;
            src_word--;
            words_left--;
            *dest_word = word;
            dest_word--;
        } while (words_left > 0);
    }
}

/* Sums field_4 across the requested number of resource_cache_records entries. */
s32 sum_resource_bytes(s32 entry_count) {
    s32 sum;
    s32 entry_index;

    sum = 0;
    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        sum += resource_cache_records[entry_index].size;
    }
    return sum;
}

/* Finds the cache entry matching a three-part key, or returns the end index with bit 31 set. */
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

/* Shifts cache records back one slot and moves their data backward by the requested byte offset. */
void shift_resource_entries_and_data(s32 count, s32 data_offset) {
    ResourceCacheEntry *entries;
    TownResourceContext *state;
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

/* Saves a cached resource in scratch space, shifts earlier entries, and restores it at the cache front. */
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

/* Returns the resource descriptor matching three packed key fields, or NULL at the table terminator. */
u32 *find_packed_resource_descriptor(s32 key_flag, s32 key_high, s32 key_low) {
    u32 *value_ptr;
    u32 *entry;
    u32 packed_key;
    u32 high_mask;
    u32 low_mask;

    entry = packed_resource_descriptor_table_pointer;
    if (entry[1] != 0) {
        high_mask = 0x3F000000;
        low_mask = 0x007F0000;
        value_ptr = entry + 1;
        do {
            packed_key = *entry;
            if ((key_flag == ((packed_key >> 0x17) & 1)) && (key_high == ((packed_key & high_mask) >> 0x18))
            && (key_low == ((packed_key & low_mask) >> 0x10))) {
                return (u32 *)*value_ptr;
            }
            value_ptr += 2;
            entry += 2;
        } while (*value_ptr != 0);
    }
    return NULL;
}

/* Makes room at the front of the resource cache, records the descriptor, and starts its CD read. */
s32 install_resource_descriptor_at_front(s32 kind, s32 state, s32 value, s32 start_index)
{
    s32 alloc_size;
    s32 available;
    s32 index;
    u32 *allocation;
    ResourceCacheEntry *entry;
    ResourceCacheEntry *entry_base;
    ResourceCacheEntry *table;

    index = start_index;
    allocation = find_packed_resource_descriptor(kind, state, value);
    if (allocation == 0) {
        return 0;
    }

    alloc_size = ((*allocation >> 11) + 1) << 11;
    available = 0x8000 - sum_resource_bytes(index);
    if (alloc_size > 0x7FFF) {
        index = 0;
        reset_resource_entry(index);
    } else if (available < alloc_size) {
        entry_base = resource_cache_records;
        entry = &entry_base[index];
        available += entry->size;
        reset_resource_entry(index);
        while (available < alloc_size) {
            entry--;
            index--;
            available += entry->size;
            reset_resource_entry(index);
        }
    }

    shift_resource_entries_and_data(index, alloc_size);
    reset_resource_entry(index + 1);
    table = resource_cache_records;
    table[0].kind = kind;
    table[0].group = state;
    table[0].id = value;
    table[0].size = alloc_size;
    start_cd_read(allocation, town_resource_buffer);
    return 0;
}

/*
 * Finds the resource key or installs it when absent, then moves a nonzero resulting index to the
 * front of the cache.
 */
void ensure_resource_at_front(s32 resource_flag, s32 resource_group, s32 resource_id) {
    s32 entry_index;

    entry_index = find_resource_index_by_key(resource_flag, resource_group, resource_id);
    if (entry_index < 0) {
        entry_index = install_resource_descriptor_at_front(resource_flag, resource_group, resource_id, entry_index & 0x7FFFFFFF);
    }
    if (entry_index != 0) {
        move_resource_to_front(entry_index);
    }
}

/* Resolves tagged object resource data through the cache, or uses the direct data pointer, then runs
   its script. */
void submit_object_resource_data(TownObjectRecord *object) {
    TownSpawnEntry *item;
    u32 tag_mask;
    u32 extra_flags;
    s32 option_bit;
    u32 high_field;
    u32 middle_field;
    u8 *data;
    u32 data_base;
    u32 data_offset;

    item = object->spawn_entry;
    if ((item != 0) && (tag_mask = item->creation_argument & 0xC0000000, tag_mask == 0xC0000000)) {
        town_resource_context.slot = object->slot;
        option_bit = (item->creation_argument >> 23) & 1;
        town_resource_context.bank = option_bit;
        high_field = (item->creation_argument & 0x3F000000) >> 24;
        town_resource_context.entry_index = high_field;
        middle_field = (item->creation_argument & 0x007F0000) >> 16;
        town_resource_context.resource_id = middle_field;
        extra_flags = item->callback_id;
        if ((extra_flags & tag_mask) == tag_mask) {
            town_resource_context.extra_group = (extra_flags & 0x3F000000) >> 24;
            town_resource_context.extra_id = (item->callback_id & 0x007F0000) >> 16;
        }
        ensure_resource_at_front(option_bit, high_field, middle_field);
        data_base = 0x80016000;
        data_offset = (u16)item->creation_argument;
        data = (u8 *)(data_base + data_offset);
    } else {
        data = (u8 *)object->creation_argument;
    }
    call_script(data);
}

/*
 * Walks eight-byte resource descriptors until their second word is zero, extracts the
 * flag/group/ID bit fields, and ensures each resource is at the cache front.
 */
void ensure_packed_resource_list(PackedResourceEntry *entries) {
    u32 packed_fields;

    if (entries->descriptor != 0) {
        do {
            packed_fields = entries->packed_key;
            ensure_resource_at_front(
                (packed_fields >> 0x17) & 1,
                (u32)(packed_fields & 0x3F000000) >> 0x18,
                (u32)(packed_fields & 0x7F0000) >> 0x10
                );
            entries++;
        } while (entries->descriptor != 0);
    }
}
