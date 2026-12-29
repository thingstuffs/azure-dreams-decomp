#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/shop/grid_menu.h"
#include "shared/item_ids.h"

typedef s32 (*Callback)(struct DungeonItemEntry *);


/* Returns the total price of the selected items of the list: buy prices in mode 0, else sell prices. */
s32 sum_flagged_terminated_entries(DungeonItemEntry *item, s32 price_mode) {
    s32 total;
    Callback get_price;

    total = 0;
    while (item->kind != ITEM_KIND_NONE) {
        if (item->flags & SHOP_ENTRY_SELECTED) {
            if (price_mode == SHOP_PRICE_BUY) {
                get_price = town_scene_root->services->get_item_buy_money;
            } else {
                get_price = town_scene_root->services->get_item_sell_money;
            }
            total += get_price(item);
        }
        item++;
    }
    return total;
}
