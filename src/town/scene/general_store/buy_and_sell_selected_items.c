/* Dispatch value handler modes. */
#include "town/scene/general_store/purchase_and_sale_entries.h"
#include "town/scene.h"
#include "town/shop/state.h"

/* Include the first entry for the purchase transaction. */
void buy_flagged_entries_b(DungeonItemEntry *entries) {
    apply_shop_transaction(entries, SHOP_TRANSACTION_BUY);
}

/* Skip the header entry for the sale transaction. */
void sell_flagged_entries_b(DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, SHOP_TRANSACTION_SELL);
}
