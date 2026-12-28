#include "common.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
#include "town/scene/object.h"
#include "town/data.h"

#include "town/scene/active_object_records_g00710.h"

/* Keep the selected index of the closed shop and return its result. */
s32 cache_weapon_shop_selection_and_return_result(void) {
    GridMenuObject *shop = NODE_BODY(weapon_shop_grid_handle);
    weapon_shop_selected_index = shop->selected_index;
    return shop->result;
}
