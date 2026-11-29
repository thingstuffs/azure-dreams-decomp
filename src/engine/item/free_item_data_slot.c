#include "common.h"
#include "shared/resident_resources.h"
#include "engine/item.h"
#include "sdk/libc.h"

/* Clear the selected record and its paired values when the index is below 20. */
void free_item_data_slot(int first_value, int second_value)
{
    s32 record_index = find_item_data_slot(first_value, second_value);

    if (record_index < 0x14) {
        bzero(&GAME_STATE->item_data[record_index], 0x13);
        GAME_STATE->item_data_keys[record_index].a = 0;
        GAME_STATE->item_data_keys[record_index].b = 0;
    }
}
