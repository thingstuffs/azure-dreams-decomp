#include "town/shop/item_move_menu_selection_and_paging.h"
#include "town/menu.h"
#include "shared/object_node.h"

/* Refresh the alternate storage menu on this node. */
void update_and_finalize_record_node(ObjectNodeHeader *node) {
    refresh_storage_page_slots_and_indicators(NODE_BODY(node));
}
