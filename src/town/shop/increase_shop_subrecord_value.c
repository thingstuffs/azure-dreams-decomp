#include "common.h"
#include "town/shop.h"
#include "town/shop_callbacks_api.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "shared/object_node.h"

/* Open the window's display block by 0x200 per tick, clamp the ramp at 0x1000, and switch handlers at the limit. */
void increase_shop_subrecord_value(ShopWindow *window) {
    ItemMenuDisplayBlock *display;
    ItemMenuDisplayBlock *updated_display;

    display = window->links.display;
    display->ramp = (u16) (display->ramp + 0x200);
    updated_display = window->links.display;
    if ((s16) updated_display->ramp >= 0x1000) {
        updated_display->ramp = 0x1000U;
        NODE_HEADER(window)->update_callback = &fade_shop_change_indicators;
    }
}
