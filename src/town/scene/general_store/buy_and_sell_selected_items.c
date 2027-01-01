/* Dispatch value handler modes. */
#include "town/scene/general_store/purchase_and_sale_entries.h"
#include "town/scene.h"
#include "town/shop/state.h"

/* Include the first entry for the purchase transaction. */
void process_lshop_entries_default(DungeonItemEntry *entries) {
    apply_shop_transaction(entries, SHOP_TRANSACTION_BUY);
}

/* Skip the header entry for the sale transaction. */
void process_lshop_entries_after_header(DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, SHOP_TRANSACTION_SELL);
}
