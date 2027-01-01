/* Wrappers that buy the selected entries of a list, or sell those after its header entry; furniture is left out. */
#include "town/scene/common/buy_and_sell_selected_items.h"
#include "town/scene.h"
#include "shared/town_dispatch_data.h"
#include "town/shop/state.h"

/* Buys the selected entries of the list; furniture is left out. */
void buy_flagged_entries_c(TownFlaggedSceneEntryTable *entries) {
    apply_shop_transaction(entries->entries, SHOP_TRANSACTION_BUY);
}

/* Sell the flagged entries that follow the four-byte header. */
void sell_flagged_entries_c(DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, SHOP_TRANSACTION_SELL);
}
