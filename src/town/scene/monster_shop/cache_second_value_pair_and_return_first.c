#include "town/data.h"
#include "common.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
#include "town/shop.h"

#include "town/scene.h"

/* Save the shop's selected index in shop_scene_selected_index and return the shop's result. */
s32 cache_second_value_pair_and_return_first(void) {
    GridMenuObject *shop;

    shop = NODE_BODY(shop_scene_registration_handle);
    shop_scene_selected_index = shop->selected_index;
    return shop->result;
}
