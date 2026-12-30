#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/scene/money.h"
#include "town/shop/grid_menu.h"


/* Stores the mode-one total of the shared flagged entries. */
s32 compute_scene_shop_price_total(void) {
    return scene_shop_price_total = sum_flagged_terminated_entries(scene_shop_item_entries, SHOP_PRICE_SELL);
}
