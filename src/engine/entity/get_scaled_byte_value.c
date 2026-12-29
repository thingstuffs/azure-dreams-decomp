#include "engine/item.h"
#include "shared/dungeon_item_entries.h"

/* Returns the signed byte scaled by ten times the scale, or unchanged if the scale is zero. */
int get_coin_value(DungeonItemEntry *item) {
    int scale = item->flags & 0x1F;
    int amount = item->amount;

    if (scale != COIN_VALUE_UNITS) {
        amount = amount * (10 * scale);
    }
    return amount;
}
