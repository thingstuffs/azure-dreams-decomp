/* Free an item data slot or clear the keys of one or all slots while retaining their data. */
#include "common.h"
#include "shared/resident_resources.h"
#include "engine/item.h"
#include "sdk/libc.h"
#include "slus.h"

/* Clear the selected record and its paired values when the index is below 20. */
void free_item_data_slot(int kind, int subtype) {
    s32 record_index = find_item_data_slot(kind, subtype);

    if (record_index < 0x14) {
        bzero(&GAME_STATE->item_data[record_index], 0x13);
        GAME_STATE->item_data_keys[record_index].category = 0;
        GAME_STATE->item_data_keys[record_index].record_index = 0;
    }
}

/* Finds the item data slot and clears both halfwords when the returned index is below 20. */
void item_clear_recorded_category_pair(int kind, int subtype) {
    int index = find_item_data_slot(kind, subtype);
    if (index < 0x14) {
        GAME_STATE->item_data_keys[index].category = 0;
        GAME_STATE->item_data_keys[index].record_index = 0;
    }
}

/* Clears the table of item data keys (item category and index pairs). */
void clear_item_data_slot_keys(void) {
    bzero(GAME_STATE->item_data_keys, 0x50);
}
