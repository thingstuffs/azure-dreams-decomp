#include "common.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
#include "town/scene.h"

#include "town/data.h"
#include "town/scene/service/carpenter_row_data.h"

/* Cache the current carpenter row index and return its result. */
s32 cache_carpenter_selection_and_return_result(void) {
    GridMenuObject *shop = NODE_BODY(carpenter_shop_handle);
    carpenter_cached_row_index = shop->selected_index;
    return shop->result;
}
