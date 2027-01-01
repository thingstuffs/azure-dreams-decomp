#include "town/shop.h"

void fill_stored_item_page_labels(ItemMenuPart **outputs, StorageOwner *storage) {
    ItemMenuInputObject *source = storage->owner;
    fill_item_page_labels(outputs, &source->groups[ITEM_MOVE_MENU_STORAGE], source->lists[ITEM_MOVE_MENU_STORAGE]);
}
