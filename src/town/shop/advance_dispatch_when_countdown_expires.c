#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"
#include "town/shop/shop_state_initialization_g00599.h"

/* After a short countdown, switch to the twin shop input if dispatch_mode is set, else show the item name and switch
 * to grid input. */
void advance_dispatch_when_countdown_expires(GridMenuObject *state_data) {
    void *handler;

    if (--state_data->repeat_ticks == 0) {
        if (state_data->dispatch_mode != 0) {
            handler = handle_twin_shop_input;
        } else {
            refresh_selected_item_name_with_fallback(state_data);
            handler = handle_grid_menu_input;
        }
        NODE_HEADER(state_data)->update_callback = handler;
    }
}
