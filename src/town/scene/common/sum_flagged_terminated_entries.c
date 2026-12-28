#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"

typedef s32 (*Callback)(struct DungeonItemEntry *);


/* Returns the total price of the selected items of the list: buy prices in mode 0, else sell prices. */
s32 sum_flagged_terminated_entries(DungeonItemEntry *item, s32 callback_mode) {
    s32 total;
    Callback callback;

    total = 0;
    while (item->kind != 0) {
        if (item->flags & SHOP_ENTRY_SELECTED) {
            if (callback_mode == 0) {
                callback = town_scene_root->services->get_item_buy_money;
            } else {
                callback = town_scene_root->services->get_item_sell_money;
            }
            total += callback(item);
        }
        item++;
    }
    return total;
}
