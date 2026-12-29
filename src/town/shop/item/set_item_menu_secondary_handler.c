#include "town/shop/item_menu_actions.h"
#include "town/shop/item.h"

/* Installs release_item_menu_record_child as the node update callback. */
void set_item_menu_secondary_handler(ObjectNodeHeader *owner) {
    owner->update_callback = release_item_menu_record_child;
}
