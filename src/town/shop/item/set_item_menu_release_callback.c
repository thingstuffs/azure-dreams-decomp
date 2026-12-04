#include "town/shop/item_menu_actions.h"
#include "town/shop/item.h"

/* Installs release_item_menu_object as the node update callback. */
void set_item_menu_release_callback(ItemMenuStateNode *owner) {
    owner->header.update_callback = &release_item_menu_object;
}
