/* Item pointer removal. */
#include "town/item/carried_item_removal_by_pointer.h"
#include "town/shop.h"
#include "shared/game_state.h"

/* Return the first matching value index, or the number of entries searched. */
s32 find_value_index_or_count(DungeonItemEntry **items, DungeonItemEntry *target_item, s32 count) {
    DungeonItemEntry **item_cursor;
    s32 index;

    item_cursor = items;
    index = 0;
    while (index < count && target_item != *item_cursor) {
        index += 1;
        item_cursor += 1;
    }
    return index;
}

/* del_t_item_w_ptr: Find the town item pointer and delete its table entry. */
void del_t_item_w_ptr(DungeonItemEntry *item_ptr) {
    DungeonItemEntry **items = GAME_STATE->item_list;
    remove_selected_entry_from_list(items, find_value_index_or_count(items, item_ptr, CARRIED_ITEM_COUNT));
}
