#include "town/shop.h"
#include "town/shop/storage_menu.h"
#include "common.h"


/* Passes the source data and its parameter to the destination component. */
void fill_storage_page_slots(StorageOwner *storage) {
    StorageSource *source_data;

    source_data = storage->owner;
    fill_ten_paged_output_slots(&storage->parts[6], &source_data->page, source_data->entries);
}
