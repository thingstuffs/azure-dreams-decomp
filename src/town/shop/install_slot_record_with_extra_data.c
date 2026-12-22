#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"


/* Copies a record into the pointer table and initializes extra data for tag 0x13. */
void install_slot_record_with_extra_data(s32 entry_index, const DungeonItemEntry *source) {
    DungeonItemEntry *record;
    s32 tag;
    s32 data_slot;

    record = find_unused_default_pool_slot();
    record->subtype = source->subtype;
    record->kind = source->kind;
    record->amount = source->amount;
    tag = record->kind;
    record->flags = source->flags;
    if (tag == 0x13) {
        data_slot = find_first_vacant_record(GAME_STATE->item_monsters, 0x14);
        GAME_STATE->item_monsters[data_slot] = town_slot_snapshot;
        record->flags = (record->flags & 0xC0) | data_slot;
    }
    GAME_STATE->item_list[entry_index] = record;
    GAME_STATE->item_list[entry_index + 1] = 0;
}
