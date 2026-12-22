#include "common.h"
#include "town/shop/object.h"
#include "town/shop/shop_window_layout_g00610.h"

/* Mark the shop window of the node active. */
void set_shop_object_ready(ObjectNodeHeader *node) {
    ShopWindow *window = NODE_BODY(node);

    window->active = 1;
}
