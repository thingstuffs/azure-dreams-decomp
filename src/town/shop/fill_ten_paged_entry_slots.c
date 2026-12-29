#include "common.h"
#include "engine/item.h"
#include "town/shop.h"


/* Build amount and status labels for up to ten items on the current page. Leave unused slots untouched. */
void fill_ten_paged_entry_slots(ItemMenuPart **outputs, StoragePage *page_info, DungeonItemEntry **entries_base) {
    s32 i;
    s32 entry_index = page_info->current * ITEM_MENU_PAGE_SIZE;

    for (i = 0; i < ITEM_MENU_PAGE_SIZE && entry_index < page_info->count; i++, entry_index++) {
        outputs[i]->handler = create_item_label(entries_base[entry_index]);
    }
}
