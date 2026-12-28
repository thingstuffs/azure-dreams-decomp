#include "common.h"
#include "shared/object_flags.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "shared/object_node.h"
#include "engine/item.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Fade out the shop window: halve its ramp and narrow it; once the ramp is below 17, release its parts and mark it
 * for removal. */
void fade_out_shop_window(ShopWindow *window) {
    u16 decay_value;
    s32 decay_shifted;
    ItemMenuDisplayBlock *decay_state;
    ItemMenuDisplayBlock *counter_state;

    decay_state = window->links.display;
    decay_value = decay_state->scale_y;
    decay_shifted = decay_value << 0x10;
    decay_state->scale_y = decay_value - ((s32) ((decay_shifted >> 0x10) + ((u32) decay_shifted >> 0x1F)) >> 1);
    counter_state = window->links.display;
    counter_state->scale_x -= 0x100;
    if (window->links.display->scale_y < 0x11) {
        release_null_terminated_entries(window->part_buffers);
        reset_five_shop_slots(window);
        NODE_MARK_REMOVE(window);
    }
}
