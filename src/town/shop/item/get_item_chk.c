#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* Return the next free position in the carried item list, or -1 if it already holds 20 items. */
s32 get_item_chk(void) {
    s32 item_index;
    s32 invalid_index;

    item_index = count_nonzero_entries(GAME_STATE->item_list);
    invalid_index = -1;
    if (item_index >= CARRIED_ITEM_COUNT) {
        return invalid_index;
    }
    return item_index;
}
