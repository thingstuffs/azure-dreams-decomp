#include "common.h"
#include "town/shop/state.h"

/* Select the first callback and return the entry count. */
s32 set_item_menu_flag_and_return_one(u8 *entry_ids, struct DungeonItemEntry *unused_entry) {
    entry_ids[0] = 1;
    return 1;
}
