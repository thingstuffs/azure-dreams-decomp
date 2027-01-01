#include "common.h"
#include "shared/resident_resources.h"
#include "engine/item.h"
#include "engine/util.h"

/*
 * Gives each item record named by the 20 item data keys the data slot of the same index; keys of category 0 are
 * skipped.
 */
void assign_item_category_data_blocks(void) {
    ResourceCategoryPair *item_pair = GAME_STATE->item_data_keys;
    ItemDataSlotRecord *item_data = GAME_STATE->item_data;
    ItemCategory *category_table;
    s32 pair_index = 0;

    category_table = itemCategoryTable;
    for (; pair_index < 20; pair_index++) {
        if (item_pair->category != 0) {
            ItemRecord *records = category_table[item_pair->category].records.full;
            records[item_pair->record_index].unidentified_name = item_data->unidentified_name;
        }
        item_pair++;
        item_data++;
    }
}
