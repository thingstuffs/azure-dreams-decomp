#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"

/* Advance the five-step fixed-point ramp and switch callbacks after the final step. */
void advance_five_step_fixed_point_ramp(ItemMenuObject *menu) {
    menu->links.display->scale_y = (menu->open_step << 0xC) / 5;
    menu->open_step++;
    if (menu->open_step >= 6) {
        NODE_HEADER(menu)->update_callback = &fade_menu_side_indicators;
    }
}
