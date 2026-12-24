#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "shared/item_ids.h"


/* Copies a record into the pointer table and initializes extra data for tag 0x13. */
void install_slot_record_with_extra_data(s32 entry_index, const DungeonItemEntry *item) {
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
        data_slot = find_first_vacant_record(GAME_STATE->item_monsters, 0x14);
        GAME_STATE->item_monsters[data_slot] = town_slot_snapshot;
        record->flags = (record->flags & ~(FAMILIAR_RECORD_MASK | ITEM_IN_USE)) | data_slot;
    }
    GAME_STATE->item_list[entry_index] = record;
    GAME_STATE->item_list[entry_index + 1] = 0;
}
