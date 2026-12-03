/* Resource descriptor queueing, slot reuse, and deferred loading. */
#include "dungeon/level/townload.h"
#include "dungeon/level.h"
#include "engine/scene.h"


s32 resource_value_table_contains(void *value) {
    s32 i = 0;

    while (town_resource_ids[i] != 0) {
        if (value == town_resource_ids[i]) {
            return 1;
        }
        i++;
    }
    return 0;
}

/* Checks whether any of the 15 queued descriptors appears in the resource value table. */
s32 has_listed_resource_in_slots(void) {
    s32 slot;
    u8 *entry_indices;
    void **entries;
    s32 any_found;

    slot = 0;
    entry_indices = town_resource_queue;
    entries = town_resource_descriptors;
    for (; slot < 0xF; slot++) {
        s32 found = resource_value_table_contains(entries[*(u8 *)((u32)slot + (unsigned long)entry_indices)]);

        if (found != 0) {
            any_found = 1;
            return any_found;
        }
    }
    any_found = 0;
    return any_found;
}

/*
 * Searches the first 15 queued town resource indices for descriptor town_character_reusable_resource; returns the slot
 * or -1.
 */
s32 find_slot_for_resource_entry(void) {
    s32 slot_index = 0;
    u8 *entry_indices = town_resource_queue;
    void **entry_table = town_resource_descriptors;
    u8 *target_entry = town_character_reusable_resource;

    do {
        if (entry_table[*(u8 *)((s32)slot_index + (unsigned long)entry_indices)] == target_entry)
            return slot_index;
        slot_index++;
    } while (slot_index < 15);
    return -1;
}

/* Queues a resource in a reusable slot or the first empty slot, maintaining a zero terminator on append. */
void reserve_twch_load(s32 character_id) {


    s32 i;
    s32 found;

    found = resource_value_table_contains(town_resource_descriptors[character_id]);
    i = 0;
    if (found != 0) {
        i = find_slot_for_resource_entry();
        if (i >= 0) {
            town_resource_queue[i] = character_id;
            return;
        }
        i = 0;
    }

    do {
        if (town_resource_queue[i] == 0) {
            town_resource_queue[i] = character_id;
            town_resource_queue[i + 1] = 0;
            return;
        }
        i++;
    } while (i < 15);
}

/* Loads the queued resources, then resets the queue to entry 1 or empty based on the resource value table. */
void load_reserved_slot_resources(void) {
    s32 slot;
    u8 *entry_id;

    for (slot = 0; slot < 15; slot++) {
        entry_id = &town_resource_queue[slot];
        if (*entry_id != 0) {
            file_load_com(town_resource_descriptors[*entry_id]);
        }
    }
    if (has_listed_resource_in_slots() != 0) {
        town_resource_queue[0] = 1;
        town_resource_queue[1] = 0;
        return;
    }
    town_resource_queue[0] = 0;
    return;
}
