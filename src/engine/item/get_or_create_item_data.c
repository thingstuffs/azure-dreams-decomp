#include "common.h"

#include "engine/item.h"
#include "sdk/libc.h"

/* Return existing item data, or allocate, clear, and register it. */
ItemDataSlotRecord *get_or_create_item_data(s32 category, s32 index) {
    ItemDataSlotRecord *item_data;
    ItemCategory *categories;

    item_data = get_item_data_record(category, index);

    if (item_data == NULL) {
        item_data = alloc_item_data_slot(category, index);
        if (item_data != NULL) {
            bzero(item_data, 0x13);
            categories = itemCategoryTable;
            categories[category].records.full[index].unidentified_name = item_data->unidentified_name;
        }
    }

    return item_data;
}
