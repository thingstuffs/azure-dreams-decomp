#include "shared/item_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Returns whether the item may be selected: in price mode 0, carried plus selected items must be under 20; buildings
 * and furniture are exempt. */
s32 has_room_for_shop_item(GridMenuObject *grid) {
    s32 total;

    if (grid->price_mode == SHOP_PRICE_BUY) {
        if (grid->entry_base[grid->selected_index].kind >= ITEM_KIND_BUILDING &&
            grid->entry_base[grid->selected_index].kind <= ITEM_KIND_FURNITURE) {
            return 1;
        }
        total = count_town_items_at_fixed_table();
        total += count_selected_inventory_items(grid->entry_base);
        return total < CARRIED_ITEM_COUNT;
    }
    return 1;
}
