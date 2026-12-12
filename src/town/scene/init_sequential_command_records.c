#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene.h"

/* Initialize fifteen four-byte records with sequential IDs and append a zero terminator. */
DungeonItemEntry *init_sequential_command_records(DungeonItemEntry *records) {
    s32 record_count = 0;
    s32 record_id = 1;
    s32 initial_value = 0x19;
    DungeonItemEntry *record = records;
    DungeonItemEntry *terminator;

    do {
        record = records + record_count;
        record->subtype = record_id;
        record->kind = initial_value;
        record->flags = 0;
        record->amount = 0;
        record_count += 1;
        record_id += 1;
    } while (record_id < 0x10);

    terminator = (DungeonItemEntry *)((u32)(record_count * 4) + (unsigned long)records);
    terminator->kind = 0;
    terminator->subtype = 0;
    return records;
}

/* MECHANISM: Frameless leaf; a2 stays natural while a1/a3/v1/v0 hold the retail roles.
   Naming the invariant a3 before the pointer init fixes the opening emission order.
   An ordered u32 tail sum preserves retail's addu v0,v0,a0 operand order. */
