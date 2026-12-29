#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/scene.h"
#include "shared/item_ids.h"

/* Build fifteen four-byte meal entries with subtypes 1 through 15 and cleared flags and amounts. Terminate the list
 * with zero kind and subtype. */
DungeonItemEntry *init_fifteen_meal_items(DungeonItemEntry *records) {
    s32 record_count = 0;
    s32 record_id = 1;
    s32 item_kind = ITEM_KIND_MEAL;
    DungeonItemEntry *record = records;

    do {
        record = records + record_count;
        record->subtype = record_id;
        record->kind = item_kind;
        record->flags = 0;
        record->amount = 0;
        record_count += 1;
        record_id += 1;
    } while (record_id < 0x10);

    records[record_count].kind = ITEM_KIND_NONE;
    records[record_count].subtype = 0;
    return records;
}

/* The terminator address is summed in this order because the original does it so. */
