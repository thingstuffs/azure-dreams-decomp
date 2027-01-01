
#include "common.h"
#include "town/scene/common/shop_transactions.h"
#include "town/system.h"

/* Purchases include the first entry. */
void buy_flagged_entries(struct DungeonItemEntry *entries) {
    apply_shop_transaction(entries, SHOP_TRANSACTION_BUY);
}

/* Sales start after the header entry. */
void sell_flagged_entries(struct DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, SHOP_TRANSACTION_SELL);
}
