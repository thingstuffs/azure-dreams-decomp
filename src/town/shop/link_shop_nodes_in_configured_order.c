#include "common.h"
#include "engine/texture.h"
#include "town/shop.h"
#include "town/data.h"

/* Links the shop nodes in shop_node_order (limit 31) and returns the chain. */
ItemMenuPart *link_shop_nodes_in_configured_order(struct ShopWindowWidgets *node_table) {
    return build_reverse_indexed_chain(node_table, shop_node_order, 31);
}
