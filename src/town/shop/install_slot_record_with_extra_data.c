#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"


/* Copies a record into the pointer table and initializes extra data for tag 0x13. */
void install_slot_record_with_extra_data(s32 entry_index, void *source) {
    const u8 *source_bytes = source;
    DungeonItemEntry *record;
    s32 tag;
    s32 data_slot;

    record = find_unused_default_pool_slot();
    record->unk_00 = source_bytes[0];
    record->kind = source_bytes[1];
    record->amount = source_bytes[2];
    tag = record->kind;
    record->unk_03 = source_bytes[3];
    if (tag == 0x13) {
        data_slot = find_first_vacant_record((const u8 *)GAME_STATE->item_monsters, 0x14);
        *(TownSlotSnapshot *)(0x800102F0 + data_slot * 0x54) = town_slot_snapshot;
        record->unk_03 = (record->unk_03 & 0xC0) | data_slot;
    }
    GAME_STATE->item_list[entry_index] = record;
    GAME_STATE->item_list[entry_index + 1] = 0;
}
