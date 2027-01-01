#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "shared/item_ids.h"

/* Puts a copy of the item into the item list at entry_index and ends the list after it; a familiar also gets
 * town_slot_snapshot saved. */
void add_item_and_store_familiar_snapshot(s32 entry_index, const DungeonItemEntry *item) {
    DungeonItemEntry *record;
    s32 tag;
    s32 data_slot;

    record = find_unused_default_pool_slot();
    record->subtype = item->subtype;
    record->kind = item->kind;
    record->amount = item->amount;
    tag = record->kind;
    record->flags = item->flags;
    if (tag == ITEM_KIND_FAMILIAR) {
        data_slot = find_first_vacant_record(GAME_STATE->item_monsters, FAMILIAR_RECORD_COUNT);
        GAME_STATE->item_monsters[data_slot] = town_slot_snapshot;
        record->flags = (record->flags & ~(FAMILIAR_RECORD_MASK | ITEM_IN_USE)) | data_slot;
    }
    GAME_STATE->item_list[entry_index] = record;
    GAME_STATE->item_list[entry_index + 1] = NULL;
}
