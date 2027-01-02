#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/devkit.h"
#include "town/data.h"

/* Stores the price of the item with the subtype 9 and the kind 22. */
void store_callback_result_for_key(void) {
    DungeonItemEntry item = { 9, 22, 0, 0 };

    devkit_callback_lookup_result = devkit_callback_owner[0]->get_item_buy_money(&item);
}
