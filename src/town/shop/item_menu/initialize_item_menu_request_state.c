#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/state.h"
#include "town/shop/item.h"
#include "town/shop.h"



/* Binds the item-menu object to its owning menu node and state, enables it and installs its update callback. */
void initialize_item_menu_request_state(ItemMenuObject *object, ObjectNodeHeader *owner) {
    object->owner = owner;
    object->menu = NODE_BODY(owner);
    object->enabled = 1;
    ITEM_MENU_OBJECT_NODE(object)->header.update_callback = advance_item_menu_open_ramp;
}
