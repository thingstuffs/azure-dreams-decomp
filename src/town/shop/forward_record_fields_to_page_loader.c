#include "town/shop.h"

void forward_record_fields_to_page_loader(ItemMenuPart **outputs, StorageOwner *storage) {
    ItemMenuInputObject *source = storage->owner;
    fill_ten_paged_entry_slots(outputs, &source->groups[ITEM_MOVE_MENU_STORAGE], source->lists[ITEM_MOVE_MENU_STORAGE]);
}
