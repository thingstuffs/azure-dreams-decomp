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
s32 find_resource_index_by_key(s32 kind, s32 group, s32 id) {
    s32 entry_index;
    ResourceCacheEntry *entry_table;
    ResourceCacheEntry *entry;

    entry_table = resource_cache_records;
    for (entry_index = 0; entry_table[entry_index].group != RESOURCE_CACHE_END; entry_index++) {
        entry = &entry_table[entry_index];
        if ((kind == entry->kind) && (group == entry->group) && (id == entry->id)) {
            return entry_index;
        }
    }
    return entry_index - RESOURCE_INDEX_MISS_FLAG;
}

/* Shift the records one slot higher, last first. Copy each block backward by words to the requested offset,
 * starting at the block size and skipping the first word. */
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
    s32 saved_kind;
    s32 saved_group;
    s32 saved_id;
    s32 data_size;
    void *scratch_buffer;

    entries = resource_cache_records;
    entry = &entries[entry_index];
    saved_kind = entry->kind;
    saved_group = entry->group;
    saved_id = entry->id;
    data_size = entry->size;
    scratch_buffer = alloc_gpu_scratch_ring(RESOURCE_CACHE_BYTES);
    memcpy(scratch_buffer, town_resource_context.cache_buffer + sum_resource_bytes(entry_index), data_size);
    shift_resource_entries_and_data(entry_index, data_size);
    memcpy(town_resource_context.cache_buffer, scratch_buffer, data_size);
    resource_cache_records[0].kind = saved_kind;
    entries->group = saved_group;
    entries->id = saved_id;
    entries->size = data_size;
}

/* Returns the resource descriptor matching three packed key fields, or NULL at the table terminator. */
CdReadDescriptor *find_packed_resource_descriptor(s32 flag_bit, s32 high_key, s32 low_key) {
    PackedResourceEntry *entry;

    for (entry = packed_resource_descriptor_table_pointer; entry->descriptor != NULL; entry++) {
        if (flag_bit == ((entry->packed_key >> RESOURCE_BANK_SHIFT) & RESOURCE_BANK_VALUE_MASK) &&
            high_key == ((entry->packed_key & RESOURCE_GROUP_MASK) >> RESOURCE_GROUP_SHIFT) &&
            low_key == ((entry->packed_key & RESOURCE_ID_MASK) >> RESOURCE_ID_SHIFT)) {
            return entry->descriptor;
        }
    }
    return NULL;
}

/* Makes room at the front of the resource cache, records the entry's key and size there, and reads its data from CD. */
s32 install_resource_descriptor_at_front(s32 kind, s32 group, s32 id, s32 start_index) {
    s32 alloc_size;
    s32 available;
    s32 index;
    CdReadDescriptor *descriptor;
    ResourceCacheEntry *entry;
    ResourceCacheEntry *entry_base;
    ResourceCacheEntry *table;

    index = start_index;
    descriptor = find_packed_resource_descriptor(kind, group, id);
    if (descriptor == NULL) {
        return 0;
    }

    alloc_size = ((descriptor->byte_count >> 11) + 1) << 11;
    available = RESOURCE_CACHE_BYTES - sum_resource_bytes(index);
    if (alloc_size > RESOURCE_CACHE_MAX_BEFORE_RESET) {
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
void ensure_resource_at_front(s32 kind, s32 group, s32 id) {
    s32 entry_index;

    entry_index = find_resource_index_by_key(kind, group, id);
    if (entry_index < 0) {
        entry_index = install_resource_descriptor_at_front(kind, group, id, entry_index & RESOURCE_INDEX_MASK);
    }
    if (entry_index != RESOURCE_INDEX_FRONT) {
        move_resource_to_front(entry_index);
    }
}

/* Runs the script of a town object: from a loaded resource image when its spawn entry names one, else from the
 * address in the object. */
void run_town_object_script(SceneCollider *collider) {
    /* A town object begins with its collider. A minigame body may hold it further in, with its script 0x48 behind
     * it and zero in the place of spawn_entry. */
    TownObjectRecord *object = (TownObjectRecord *)collider;
    TownSpawnEntry *spawn_entry;
    u32 tag_mask;
    u32 callback_word;
    s32 bank;
    u32 group;
    u32 resource_id;
    u8 *script;
    u16 data_offset;

    spawn_entry = object->spawn_entry;
    if ((spawn_entry != NULL) && (tag_mask = spawn_entry->creation_argument.resource_key_or_address & SPAWN_WORD_KEY,
                                  tag_mask == SPAWN_WORD_KEY)) {
        town_resource_context.slot = object->slot;
        bank =
            (spawn_entry->creation_argument.resource_key_or_address >> RESOURCE_BANK_SHIFT) & RESOURCE_BANK_VALUE_MASK;
        town_resource_context.bank = bank;
        group = (spawn_entry->creation_argument.resource_key_or_address & RESOURCE_GROUP_MASK) >> RESOURCE_GROUP_SHIFT;
        town_resource_context.entry_index = group;
        resource_id = (spawn_entry->creation_argument.resource_key_or_address & RESOURCE_ID_MASK) >> RESOURCE_ID_SHIFT;
        town_resource_context.resource_id = resource_id;
        callback_word = spawn_entry->callback.word;
        if ((callback_word & tag_mask) == tag_mask) {
            town_resource_context.extra_group = (callback_word & RESOURCE_GROUP_MASK) >> RESOURCE_GROUP_SHIFT;
            town_resource_context.object_set_index =
                (spawn_entry->callback.word & RESOURCE_ID_MASK) >> RESOURCE_ID_SHIFT;
        }
        ensure_resource_at_front(bank, group, resource_id);
        data_offset = spawn_entry->creation_argument.resource_key_or_address;
        script = LOADED_IMAGE_BASE + data_offset;
    } else {
        script = object->creation_argument.script;
    }
    call_script(script);
}

/* Brings each resource of the packed list to the front of the cache, in list order; a zero descriptor ends the
 * list. */
void ensure_packed_resource_list(PackedResourceEntry *entries) {
    u32 packed_fields;

    if (entries->descriptor != NULL) {
        do {
            packed_fields = entries->packed_key;
            ensure_resource_at_front(
                (packed_fields >> RESOURCE_BANK_SHIFT) & RESOURCE_BANK_VALUE_MASK,
                (packed_fields & RESOURCE_GROUP_MASK) >> RESOURCE_GROUP_SHIFT,
                (packed_fields & RESOURCE_ID_MASK) >> RESOURCE_ID_SHIFT);
            entries++;
        } while (entries->descriptor != NULL);
    }
}
