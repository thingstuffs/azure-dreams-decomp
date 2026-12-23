#include "common.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
#include "town/data.h"

#include "town/scene.h"

#include "town/scene/active_object_records_g00710.h"

/* Keep the selected index of the closed shop and return its result. */
s32 read_registered_entry_pair(void) {
    GridMenuObject *shop = NODE_BODY(scene_registered_entry_handle);
    registered_entry_cached_value = shop->selected_index;
    return shop->result;
}
