#include "common.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop/object.h"
#include "town/shop.h"

/* Pass the shop window and its selected entry to set_shop_slot_colors. */
void apply_shop_object_slot_colors(ObjectNodeHeader *node) {
    ShopWindow *window;

    window = NODE_BODY(node);
    set_shop_slot_colors(window, window->selected_entry);
}
