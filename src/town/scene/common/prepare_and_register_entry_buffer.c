#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/scene/active_object_records_g00710.h"


/* Prepare the carried item list for the sell menu and open the shop. Save and return sell_shop_grid_handle. */
struct ObjectNodeHeader *prepare_carried_items_and_open_shop(void) {
    clear_bytes(scene_shop_item_entries, 0x100);
    copy_item_list_and_mark_unavailable(scene_shop_item_entries);
    return sell_shop_grid_handle = town_scene_root->services->open_shop(0, SHOP_PRICE_SELL, 2, scene_shop_item_entries);
}
