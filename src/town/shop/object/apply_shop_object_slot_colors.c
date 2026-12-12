#include "common.h"
#include "m2c_compat.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop/object.h"
#include "town/shop.h"

/* Pass the shop window and its selected entry to set_shop_slot_colors. */
void apply_shop_object_slot_colors(ObjectNodeHeader *node) {
    ShopWindow *data;

    data = NODE_BODY(node);
    set_shop_slot_colors(data, data->selected_entry);
}
