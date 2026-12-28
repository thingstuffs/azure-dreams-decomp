/* Packed resource lookup, cache reordering and loading, and object script submission.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */
#include "dungeon/system/resource.h"
#include "shared/town_object.h"
#include "shared/town_scene_image.h"
#include "dungeon/system.h"
#include "engine/script.h"
#include "town/scene/resource/resource_install_g00520.h"


/* Copies byte_count / 4 words backward, starting at source + byte_count and destination + byte_count. */
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count) {
    s32 *dest_word = (s32 *)(dest_addr + byte_count);
    s32 *src_word = (s32 *)(src_addr + byte_count);
    s32 words_left;

    for (words_left = byte_count / 4; words_left > 0; words_left--) {
        *dest_word-- = *src_word--;
    }
}

/* Returns the total size in bytes of the first entry_count entries of the resource cache. */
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

/* Shifts count cache records up by one slot and their data up by data_offset bytes, the last record first. */
void shift_resource_entries_and_data(s32 count, s32 data_offset) {
    u8 *entry_data;
    s32 size;

    for (; count != 0; count--) {
        resource_cache_records[count].kind = resource_cache_records[count - 1].kind;
        resource_cache_records[count].group = resource_cache_records[count - 1].group;
        resource_cache_records[count].id = resource_cache_records[count - 1].id;
        size = resource_cache_records[count].size = resource_cache_records[count - 1].size;
        entry_data = town_resource_context.cache_buffer + sum_resource_bytes(count - 1);
        copy_words_backward_from_offset(entry_data + data_offset, entry_data, size);
    }
}
/* Saves a cached resource in scratch space, shifts earlier entries, and restores it at the cache front. */
void move_resource_to_front(s32 entry_index) {
    ResourceCacheEntry *entries;
    ResourceCacheEntry *entry;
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
    memcpy((&town_resource_context)->cache_buffer, scratch_buffer, data_size);
    resource_cache_records[0].kind = saved_field_0;
    entries->group = saved_field_1;
    entries->id = saved_field_2;
    entries->size = data_size;
}

/* Returns the resource descriptor matching three packed key fields, or NULL at the table terminator. */
CdReadDescriptor *find_packed_resource_descriptor(s32 key_flag, s32 key_high, s32 key_low) {
    PackedResourceEntry *entry;

    for (entry = packed_resource_descriptor_table_pointer; entry->descriptor != 0; entry++) {
        if (key_flag == ((entry->packed_key >> 23) & 1) && key_high == ((entry->packed_key & 0x3F000000) >> 24) &&
            key_low == ((entry->packed_key & 0x007F0000) >> 16)) {
            return entry->descriptor;
        }
    }
    return NULL;
}

/* Makes room at the front of the resource cache, records the descriptor, and starts its CD read. */
s32 install_resource_descriptor_at_front(s32 kind, s32 group, s32 id, s32 start_index)
{
    s32 alloc_size;
    s32 available;
    s32 index;
    CdReadDescriptor *descriptor;
    ResourceCacheEntry *entry;
    ResourceCacheEntry *entry_base;
    ResourceCacheEntry *table;

    index = start_index;
    descriptor = find_packed_resource_descriptor(kind, group, id);
    if (descriptor == 0) {
        return 0;
    }

    alloc_size = ((descriptor->byte_count >> 11) + 1) << 11;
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
    table[0].group = group;
    table[0].id = id;
    table[0].size = alloc_size;
    read_cd_data_and_wait(descriptor, town_resource_buffer);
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

/* Runs the script of a town object: from a loaded resource image when its spawn entry names one, else from the
 * address in the object. */
void run_town_object_script(SceneCollider *collider) {
    /* A town object begins with its collider. A minigame body may hold it further in, with its script 0x48 behind
     * it and zero in the place of spawn_entry. */
    TownObjectRecord *object = (TownObjectRecord *)collider;
    TownSpawnEntry *item;
    u32 tag_mask;
    u32 extra_flags;
    s32 option_bit;
    u32 high_field;
    u32 middle_field;
    u8 *data;
    u16 data_offset;

    item = object->spawn_entry;
    if ((item != 0) && (tag_mask = item->creation_argument.value & 0xC0000000, tag_mask == 0xC0000000)) {
        town_resource_context.slot = object->slot;
        option_bit = (item->creation_argument.value >> 23) & 1;
        town_resource_context.bank = option_bit;
        high_field = (item->creation_argument.value & 0x3F000000) >> 24;
        town_resource_context.entry_index = high_field;
        middle_field = (item->creation_argument.value & 0x007F0000) >> 16;
        town_resource_context.resource_id = middle_field;
        extra_flags = item->callback.word;
        if ((extra_flags & tag_mask) == tag_mask) {
            town_resource_context.extra_group = (extra_flags & 0x3F000000) >> 24;
            town_resource_context.object_set_index = (item->callback.word & 0x007F0000) >> 16;
        }
        ensure_resource_at_front(option_bit, high_field, middle_field);
        data_offset = item->creation_argument.value;
        data = LOADED_IMAGE_BASE + data_offset;
    } else {
        data = object->creation_argument.script;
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
                (packed_fields & 0x3F000000) >> 0x18,
                (packed_fields & 0x7F0000) >> 0x10
                );
            entries++;
        } while (entries->descriptor != 0);
    }
}
