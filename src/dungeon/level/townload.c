/* Resource descriptor queueing, slot reuse, and deferred loading.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */
#include "town/system/resource/character_load_queue.h"
#include "dungeon/level.h"
#include "engine/scene.h"
#include "town/scene/resource/resource_value_table_contains_g01112.h"


s32 resource_value_table_contains(CdReadCommand *command) {
    s32 i = 0;

    while (town_resident_read_commands[i] != 0) {
        if (command == town_resident_read_commands[i]) {
            return 1;
        }
        i++;
    }
    return 0;
}

/* Checks whether any of the 15 queued descriptors appears in the resource value table. */
s32 has_listed_resource_in_slots(void) {



    s32 entry_index;

    for (entry_index = 0; entry_index < 15; entry_index++) {
        if (resource_value_table_contains(town_resource_descriptors[town_resource_queue[entry_index]]) != 0) {
            return 1;
        }
    }

    return 0;
}

/*
 * Searches the first 15 queued town resource indices for descriptor town_character_reusable_resource; returns the slot
 * or -1.
 */
s32 find_queued_reusable_character_resource(void) {


    s32 slot_index;

    for (slot_index = 0; slot_index < 15; slot_index++) {
        if (town_resource_descriptors[town_resource_queue[slot_index]] == town_character_reusable_resource) {
            return slot_index;
        }
    }

    return -1;
}

/* Queues a resource in a reusable slot or the first empty slot, maintaining a zero terminator on append. */
void reserve_twch_load(s32 character_id) {


    s32 i;
    s32 found;

    found = resource_value_table_contains(town_resource_descriptors[character_id]);
    i = 0;
    if (found != 0) {
        i = find_queued_reusable_character_resource();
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

/* Loads the queued resources, then resets the head of the queue: to entry 1 and an end mark if a queued resource is
 * in the resource value table, else to an end mark. Later entries stay. */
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
}
