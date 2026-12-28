#include "common.h"
#include "shared/resident_resources.h"
#include "engine/item.h"


/* Returns the index of the first matching value pair, or 20 if none matches. */
int find_item_data_slot(int first_value, int second_value) {
    int entry_index;
    for (entry_index = 0; entry_index < 20; entry_index++) {
        if (GAME_STATE->item_data_keys[entry_index].category == first_value
            && GAME_STATE->item_data_keys[entry_index].record_index == second_value)
            break;
    }
    return entry_index;
}
