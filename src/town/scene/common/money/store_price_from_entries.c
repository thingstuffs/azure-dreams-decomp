#include "common.h"
#include "town/scene/money.h"
#include "shared/town_event_buffer.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/shop/grid_menu.h"

/* Computes scene_price from town_event_records using sum_selected_item_prices in mode 1. */
s32 store_price_from_entries(void) {
    return scene_price = sum_selected_item_prices(town_event_records, SHOP_PRICE_SELL);
}
