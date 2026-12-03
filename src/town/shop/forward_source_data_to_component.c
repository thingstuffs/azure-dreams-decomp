#include "town/shop.h"
#include "town/shop/storage_menu.h"
#include "common.h"
#include "m2c_compat.h"


/* Passes the source data and its parameter to the destination component. */
void forward_source_data_to_component(StorageOwner *object) {
    StorageSource *source_data;

    source_data = object->owner;
    fill_ten_paged_output_slots(&object->parts[6], &source_data->page, source_data->entries);
}
