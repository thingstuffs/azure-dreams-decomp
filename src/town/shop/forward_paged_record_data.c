#include "town/shop/storage_page.h"
#include "town/menu/alternate_page_records_g00619.h"

void forward_paged_record_data(struct ItemMenuPart **parts, AlternateStorageOwner *menu) {
    ItemMenuInputObject *source = menu->source;
    fill_ten_paged_entry_slots(parts, &source->groups[ITEM_MOVE_MENU_ITEMS], source->lists[ITEM_MOVE_MENU_ITEMS]);
}
