#include "town/shop/item_move_menu_selection_and_paging.h"
#include "town/menu.h"
#include "shared/object_node.h"

/* Refresh the carried item page of the menu on this node. */
void refresh_carried_item_page_node(ObjectNodeHeader *node) {
    refresh_bag_page_slots_and_indicators(NODE_BODY(node));
}
