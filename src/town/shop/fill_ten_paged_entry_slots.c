#include "common.h"
#include "engine/item.h"
#include "town/shop.h"


/* Convert up to ten entries from the selected page into the output slots. */
void fill_ten_paged_entry_slots(ItemMenuPart **outputs, StoragePage *page_info, DungeonItemEntry **entries_base) {
    s32 i;
    s32 entry_index = page_info->current * 10;

    for (i = 0; i < 10 && entry_index < page_info->count; i++, entry_index++) {
        outputs[i]->handler = create_item_label(entries_base[entry_index]);
    }
}
