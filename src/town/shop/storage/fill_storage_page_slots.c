#include "town/shop.h"
#include "town/shop/storage_menu.h"
#include "common.h"

/* Fills the ten storage slots, from display part 6 on, with the current page. */
void fill_storage_page_slots(StorageOwner *storage) {
    ItemMenuInputObject *source_data;

    source_data = storage->owner;
    fill_ten_paged_output_slots(&storage->parts[ITEM_PART_ICON_BASE], &source_data->groups[ITEM_MOVE_MENU_STORAGE],
                                source_data->lists[ITEM_MOVE_MENU_STORAGE]);
}
