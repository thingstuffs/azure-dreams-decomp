#include "town/shop/storage_page.h"
#include "town/shop/storage/bag_page_slots_and_indicators.h"

void forward_paged_record_data(struct ItemMenuPart **parts, AlternateStorageOwner *menu) {
    ItemMenuInputObject *source = menu->source;
    fill_ten_paged_entry_slots(parts, &source->groups[ITEM_MOVE_MENU_ITEMS], source->lists[ITEM_MOVE_MENU_ITEMS]);
}
