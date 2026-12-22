#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene.h"

/* Initialize fifteen four-byte records with sequential IDs and append a zero terminator. */
DungeonItemEntry *init_sequential_command_records(DungeonItemEntry *records) {
    s32 record_count = 0;
    s32 record_id = 1;
    s32 initial_value = 0x19;
    DungeonItemEntry *record = records;

    do {
        record = records + record_count;
        record->subtype = record_id;
        record->kind = initial_value;
        record->flags = 0;
        record->amount = 0;
        record_count += 1;
        record_id += 1;
    } while (record_id < 0x10);

    records[record_count].kind = 0;
    records[record_count].subtype = 0;
    return records;
}

/* The terminator address is summed in this order because the original does it so. */
