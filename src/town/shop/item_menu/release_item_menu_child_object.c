#include "common.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"
#include "engine/item.h"
#include "town/shop/item.h"
#include "town/shop/state.h"

// Releases what the item menu holds and asks for its removal, if there is one.
void release_item_menu_child_object(ItemMenuObjectNode *menu_node) {
    ItemMenuObject *menu;

    if (menu_node != NULL) {
        menu = &menu_node->menu;
        release_null_terminated_entries(menu_node->menu.allocations);
        clear_item_menu_entry_groups(menu->parts);
        menu_node->header.flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
