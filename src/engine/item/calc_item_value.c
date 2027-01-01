/* Compute buying and selling prices, including any adjustment made by the item category. */
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "engine/item.h"
#include "slus/data.h"
#include "slus.h"

/* The coin category takes its price from the item supplied by the value dispatcher. */
int read_second_argument_scaled_byte(s32 unused_value, struct DungeonItemEntry *item) {
    return get_coin_value(item);
}

/* Returns the selected item value scaled by its category multiplier and adjusted by its callback. */
s32 compute_item_value(DungeonItemEntry *item, s32 use_sell_price) {
    s32 multiplier;
    s32 price;
    s32 (*callback)(s32, void *, void *, void *);
    ItemCategory *category;
    ItemRecord *record;

    category = &itemCategoryTable[item->kind];
    record = category->records.full + item->subtype;

    multiplier = item_value_multipliers[category->multiplier_index];

    if (use_sell_price == 0) {
        price = record->base_buy_price * multiplier;
    } else {
        price = record->base_sell_price * multiplier;
    }

    callback = category->adjust_price;
    if (callback != NULL) {
        price = callback(price, item, category, record);
    }

    return price;
}

/* Returns the money the player gets for selling the item. */
s32 get_item_sell_money(struct DungeonItemEntry *item) {
    return compute_item_value(item, 1);
}

/* Computes the item purchase value with mode zero. */
s32 get_item_buy_money(struct DungeonItemEntry *item) {
    return compute_item_value(item, 0);
}
