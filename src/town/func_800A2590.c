#include "common.h"
#include "town/shop/item.h"
#include "town.h"
#include "shared/dungeon_item_entries.h"

extern void *copy_item_entry_to_slot(s32 slot_index, const DungeonItemEntry *source_entry);

/* set_item_w0: Packs four item parameter bytes and dispatches according to slot availability. */
void *set_item_w0(s8 item_byte_0, s8 item_byte_1, s8 item_byte_2, s8 item_byte_3) {
    DungeonItemEntry item;
    s32 slot;
    void *result;

    slot = get_item_chk();
    if (slot == -1) {
        result = 0;
    } else {
        item.subtype = item_byte_0;
        item.kind = item_byte_1;
        item.amount = item_byte_2;
        item.flags = item_byte_3;
        result = copy_item_entry_to_slot(slot, &item);
    }
    return result;
}
