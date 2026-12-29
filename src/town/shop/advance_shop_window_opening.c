#include "common.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "shared/object_node.h"

/* Open the window's display block by 0x200 per tick, clamp the ramp at 0x1000, and switch handlers at the limit. */
void advance_shop_window_opening(ShopWindow *window) {
    ItemMenuDisplayBlock *updated_display;

    window->links.display->scale_y += 0x200;
    updated_display = window->links.display;
    if (updated_display->scale_y >= 0x1000) {
        updated_display->scale_y = 0x1000;
        NODE_HEADER(window)->update_callback = &fade_shop_change_indicators;
    }
}
