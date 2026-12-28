#include "common.h"
#include "town/shop.h"
#include "shared/object_node.h"

/* Bind the owning menu node and its state before starting the ramp. */
void bind_item_menu_owner_and_start_opening(ItemMenuObject *menu, ItemMenuStateNode *owner) {
    menu->owner = owner;
    menu->menu = &owner->state;
    NODE_HEADER(menu)->update_callback = &advance_five_step_fixed_point_ramp;
}
