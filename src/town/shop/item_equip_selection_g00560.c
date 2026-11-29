/* Item equip selection. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A218C. */
#include "town/shop/item_equip_selection_g00560.h"
#include "town/shop/item_lookup.h"
#include "shared/game_state.h"
#include "town/shop.h"

/*
 * Sets entry flag 0x20 and searches 20 four-byte slots at 0x80010248; saves a successful index at
 * 0x80012D52 and returns the search result.
 */
s32 equip_entry_and_save_slot(DungeonItemEntry *entry) {
    s32 entry_index;

    entry->unk_03 |= 0x20;
    entry_index = find_slot_index_by_address(entry, GAME_STATE->items, 0x14);
    if (entry_index != -1) {
        GAME_STATE->carry.familiar_items[0] = entry_index;
    }
    return entry_index;
}

/* set_item_equip_00: Equips the selected item, returning -1 if no item is found. */
s32 set_item_equip_00(s32 first, s32 second) {
    DungeonItemEntry *item;
    s32 result;

    item = find_item_by_kind_and_type(first, second);
    if (item == 0) {
        result = -1;
    } else {
        result = equip_entry_and_save_slot(item);
    }
    return result;
}
