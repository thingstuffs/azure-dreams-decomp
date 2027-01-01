#include "common.h"
#include "shared/game_state.h"
#include "town/shop.h"

/* Look up a free entry in the twenty-entry carried item pool. */
DungeonItemEntry *find_unused_default_pool_slot(void) {
    return find_unused_pool_slot(GAME_STATE->item_list, ITEM_MOVE_MENU_ITEMS, CARRIED_ITEM_COUNT);
}
