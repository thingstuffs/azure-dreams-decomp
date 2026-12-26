#include "common.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
#include "town/scene/object.h"
#include "town/data.h"

#include "town/scene/active_object_records_g00710.h"

/* Keep the selected index of the closed shop and return its result. */
s32 cache_object_field_and_get_id(void) {
    GridMenuObject *shop = NODE_BODY(scene_registered_data_handle);
    weapon_shop_cached_value = shop->selected_index;
    return shop->result;
}
