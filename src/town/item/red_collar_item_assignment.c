/* Item equip selection. */
#include "shared/dungeon_item_entries.h"
#include "town/item/red_collar_item_assignment.h"
#include "town/shop/item_lookup.h"
#include "shared/game_state.h"
#include "town/shop.h"

/*
 * Marks the item as in use and, if it is one of the 20 items of the game state, stores its index as the first
 * familiar's item. Returns the index or -1.
 */
s32 equip_entry_and_save_slot(DungeonItemEntry *item) {
    s32 entry_index;

    item->flags |= ITEM_IN_USE;
    entry_index = find_slot_index_by_address(item, GAME_STATE->items, CARRIED_ITEM_COUNT);
    if (entry_index != -1) {
        GAME_STATE->carry.familiar_items[COLLAR_SLOT_RED] = entry_index;
    }
    return entry_index;
}

/* set_item_equip_00: Equips the selected item, returning -1 if no item is found. */
s32 set_item_equip_00(s32 item_id, s32 item_kind) {
    DungeonItemEntry *item;
    s32 result;

    item = find_carried_item(item_id, item_kind);
    if (item == NULL) {
        result = -1;
    } else {
        result = equip_entry_and_save_slot(item);
    }
    return result;
}
