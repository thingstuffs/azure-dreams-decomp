/* Dispatch value handler modes. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8032EA2C. */
#include "town/scene/value_handler_modes_g00712.h"
#include "town/scene.h"
#include "town/shop/state.h"

/* Include the first entry for the purchase transaction. */
void process_lshop_entries_default(DungeonItemEntry *entries) {
    apply_shop_transaction(entries, 0);
}

/* Skip the header entry for the sale transaction. */
void process_lshop_entries_after_header(DungeonItemEntry *entries) {
    apply_shop_transaction(entries + 1, 1);
}
