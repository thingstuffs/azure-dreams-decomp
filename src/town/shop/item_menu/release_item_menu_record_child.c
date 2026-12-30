#include "common.h"
#include "town/shop/item_menu_actions.h"
#include "town/shop/item.h"
#include "shared/object_node.h"

/* Release the selected display, re-enable the primary menu and clear the owner's update. */
void release_item_menu_record_child(ItemMenuState *menu_state) {
    schedule_item_menu_child_release(menu_state->display_controller);
    menu_state->display_controller = NULL;
    set_item_menu_record_active(menu_state->menu_object);
    NODE_HEADER(menu_state)->update_callback = NULL;
}
