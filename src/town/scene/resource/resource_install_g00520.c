/* Resource install.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8008D588, CL:town/func_8008D5BC, CL:town/func_8008D630, CL:town/func_8008D6EC, CL:town/func_8008D7CC, CL:town/func_8008D850, CL:town/func_8008D988, PD:town/engine:800CF720.
 */
#include "town/scene/resource/resource_install_g00520.h"
#include "town/scene/resource.h"
#include "engine/script.h"
#include "dungeon/system/resource.h"

/* Look up a value by three packed key fields in the zero-value-terminated table. */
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

/* Make room for an allocation, record its metadata, and transfer its data. */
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
void submit_object_resource_data(ScriptedSceneObject *object) {
    ScriptedSpawnKey *item;
    u32 type_mask;
    u32 extra_flags;
    s32 option_bit;
    u8 *script;
    u32 high_code;
    u32 low_code;
    u8 *data_base;
    register u32 data_offset;

    item = object->item98;
    if (item != 0 && (type_mask = item->flags0 & 0xC0000000) == 0xC0000000) {
        town_resource_context.slot = object->value60;
        option_bit = (item->flags0 >> 23) & 1;
        town_resource_context.bank = option_bit;
        high_code = (item->flags0 & 0x3F000000) >> 24;
        town_resource_context.entry_index = high_code;
        low_code = (item->flags0 & 0x007F0000) >> 16;
        town_resource_context.resource_id = low_code;
        extra_flags = item->flags1;
        if ((extra_flags & type_mask) == type_mask) {
            town_resource_context.extra_group = (extra_flags & 0x3F000000) >> 24;
            town_resource_context.extra_id = (item->flags1 & 0x007F0000) >> 16;
        }
        ensure_resource_at_front(option_bit, high_code, low_code);
        data_base = (u8 *)0x80016000;
        data_offset = (u16)item->flags0;
        script = data_base + data_offset;
    } else {
        script = object->script;
    }
    call_script(script);
}

/* Unpack and dispatch each entry until its second word is zero. */
void ensure_packed_resource_list(PackedResourceEntry *entries_in) {
    PackedResourceEntry *entries;
    u32 packed_fields;
    entries = entries_in;

    entries_in = entries;
    if (entries_in->descriptor != 0) {
        do {
            packed_fields = entries_in->packed_key;
            ensure_resource_at_front(
                (packed_fields >> 0x17) & 1,
                (u32)(packed_fields & 0x3F000000) >> 0x18,
                (u32)(packed_fields & 0x7F0000) >> 0x10
                );
            entries_in++;
        } while (entries_in->descriptor != 0);
    }
}
