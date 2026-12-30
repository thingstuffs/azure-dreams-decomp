#include "common.h"
#include "engine/item.h"

/* item_data holds 20 records of 19 bytes each.
 * The table of two shorts that find_item_data_slot() indexes the same way follows it. */
/* Returns the record for the given category and item, or NULL if absent. */
ItemDataSlotRecord *get_item_data_record(int category, int item) {
    ItemDataSlotRecord *record = NULL;
    int index = find_item_data_slot(category, item);

    if (index < 0x14) {
        record = GAME_STATE->item_data + index;
    }
    return record;
}
