#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"

/* Advance the five-step fixed-point ramp and switch callbacks after the final step. */
void advance_five_step_fixed_point_ramp(ShopRecordResetObject *menu) {
    menu->step_resources->ramp = (menu->ramp_step << 0xC) / 5;
    menu->ramp_step++;
    if (menu->ramp_step >= 6) {
        NODE_HEADER(menu)->update_callback = &fade_menu_side_indicators;
    }
}
