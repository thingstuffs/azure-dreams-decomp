/* Dispatch shop values with the required entry processing mode. */

#include "common.h"
#include "town/shop/state/set_lshop_special_flag_g00699.h"
#include "town/system.h"

/* Purchases include the first entry. */
void buy_flagged_entries(struct DungeonItemEntry *entries) {
    apply_shop_transaction(entries, 0);
}

/* Sales start after the header entry. */
void sell_flagged_entries(struct DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, 1);
}
