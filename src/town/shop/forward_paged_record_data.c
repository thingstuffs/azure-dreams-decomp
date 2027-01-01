#include "town/shop/storage_page.h"
#include "town/shop/storage/bag_page_slots_and_indicators.h"

void fill_carried_item_page_labels(struct ItemMenuPart **parts, AlternateStorageOwner *menu) {
    ItemMenuInputObject *source = menu->source;
    fill_item_page_labels(parts, &source->groups[ITEM_MOVE_MENU_ITEMS], source->lists[ITEM_MOVE_MENU_ITEMS]);
}
