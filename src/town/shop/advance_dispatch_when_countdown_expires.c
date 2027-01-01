#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"
#include "town/shop/shop_menu_lifecycle_and_script_state.h"

/* After a short countdown, switch to the twin shop input if multi_select_mode is set, else show the item
 * description and switch to grid input. */
void update_shop_input_delay(GridMenuObject *grid) {
    void (*handler)(GridMenuObject *);

    if (--grid->repeat_ticks == 0) {
        if (grid->multi_select_mode != 0) {
            handler = handle_twin_shop_input;
        } else {
            refresh_selected_item_description_by_building_slots(grid);
            handler = handle_grid_menu_input;
        }
        NODE_HEADER(grid)->update_callback = handler;
    }
}
