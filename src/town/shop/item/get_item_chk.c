#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* get_item_chk: Return the item index, or -1 when it is at least 20. */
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
