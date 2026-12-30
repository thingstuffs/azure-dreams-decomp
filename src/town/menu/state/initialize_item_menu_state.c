#include "town/shop.h"
#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"
#include "town/shop/object.h"
#include "town/menu/state.h"

/*
 * Initializes the menu request for the owning menu node, binds the display link block to the display
 * block and display position, and initializes the object's part slots.
 */
void init_item_menu_state(ItemMenuObject *object, ObjectNodeHeader *owner) {
    init_item_menu_request_state(object, owner);
    init_item_menu_linked_blocks(&object->links, &object->display, &object->display_position);
    init_item_menu_object_slots(object);
}
