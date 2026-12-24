/* Resource install. */
#include "town/scene/resource/resource_install_g00520.h"
#include "shared/town_object.h"
#include "shared/town_scene_image.h"
#include "town/scene/resource.h"
#include "engine/script.h"
#include "dungeon/system/resource.h"

/* Look up a value by three packed key fields in the zero-value-terminated table. */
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

/* Make room for an allocation, record its metadata, and transfer its data. */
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
    start_cd_read(descriptor, town_resource_buffer);
    return 0;
}

/* Find or allocate the matching entry and move it to the front. */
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

/* Loads town state from item flags and dispatches the selected object value. */
void submit_object_resource_data(TownObjectRecord *object) {
    TownSpawnEntry *item = object->spawn_entry;
    u8 *script;

    if (item != 0 && (item->creation_argument & 0xC0000000) == 0xC0000000) {
        town_resource_context.slot = object->slot;
        town_resource_context.bank = (item->creation_argument >> 23) & 1;
        town_resource_context.entry_index = (item->creation_argument & 0x3F000000) >> 24;
        town_resource_context.resource_id = (item->creation_argument & 0x007F0000) >> 16;
        if ((item->callback_id & 0xC0000000) == 0xC0000000) {
            town_resource_context.extra_group = (item->callback_id & 0x3F000000) >> 24;
            town_resource_context.extra_id = (item->callback_id & 0x007F0000) >> 16;
        }
        ensure_resource_at_front(town_resource_context.bank, town_resource_context.entry_index, town_resource_context.resource_id);
        /* BYTES: The image address is a number here; as an object it is loaded by another instruction pair. */
        script = LOADED_IMAGE_BASE + (u16)item->creation_argument;
    } else {
        script = (u8 *)object->creation_argument;
    }
    call_script(script);
}

/* Unpack and dispatch each entry until its second word is zero. */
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
