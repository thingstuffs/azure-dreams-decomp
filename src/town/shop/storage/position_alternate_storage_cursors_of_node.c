#include "common.h"
#include "town/menu/digit_parts.h"
#include "town/shop.h"

void position_alternate_storage_cursors_of_node(ObjectNodeHeader *node) {
    position_alternate_storage_cursors(NODE_BODY(node));
}
