#include "common.h"
#include "shared/object_flags.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "shared/object_node.h"
#include "engine/item.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Shrink the window by halving its vertical scale and subtracting 0x100 from its horizontal scale. When the
 * vertical scale falls below 17, release the parts and mark the window for removal. */
void fade_out_shop_window(ShopWindow *window) {
    u16 decay_value;
    s32 decay_shifted;
    ItemMenuDisplayBlock *display;
    ItemMenuDisplayBlock *same_display;

    display = window->links.display;
    decay_value = display->scale_y;
    decay_shifted = decay_value << 0x10;
    display->scale_y = decay_value - ((s32) ((decay_shifted >> 0x10) + ((u32) decay_shifted >> 0x1F)) >> 1);
    same_display = window->links.display;
    same_display->scale_x -= 0x100;
    if (window->links.display->scale_y < 0x11) {
        release_null_terminated_entries(window->part_buffers);
        reset_five_shop_slots(window);
        NODE_MARK_REMOVE(window);
    }
}
