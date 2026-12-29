#include "common.h"
#include "town/shop/state.h"

/* Put ID 1 in the first item menu slot and return an entry count of one. */
s32 set_single_item_menu_entry(u8 *entry_ids, struct DungeonItemEntry *unused_entry) {
    entry_ids[0] = 1;
    return 1;
}
