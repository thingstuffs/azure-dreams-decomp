#include "common.h"
#include "shared/object_flags.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "shared/object_node.h"
#include "engine/item.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Halve a state value, decrement another, and trigger cleanup below the threshold. */
void fade_out_shop_window(ShopWindow *window) {
    u16 decay_value;
    s32 decay_shifted;
    ItemMenuDisplayBlock *decay_state;
    ItemMenuDisplayBlock *counter_state;

    decay_state = window->links.display;
    decay_value = decay_state->ramp;
    decay_shifted = decay_value << 0x10;
    decay_state->ramp = (u16) (decay_value - ((s32) ((decay_shifted >> 0x10) + ((u32) decay_shifted >> 0x1F)) >> 1));
    counter_state = window->links.display;
    counter_state->scale_x = (u16) (counter_state->scale_x - 0x100);
    if (window->links.display->ramp < 0x11) {
        release_null_terminated_entries((u16 **)window->part_buffers);
        reset_five_shop_slots(window);
        NODE_HEADER(window)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
