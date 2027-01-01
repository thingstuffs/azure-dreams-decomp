#include "common.h"
#include "town/shop.h"
#include "town/shop/storage_menu.h"

void refresh_stored_item_page_node(ObjectNodeHeader *node) {
    refresh_stored_item_page(NODE_BODY(node));
}
