#include "common.h"
#include "town/menu/digit_parts.h"
#include "town/shop.h"

void position_decimal_digits_node(ObjectNodeHeader *node) {
    set_item_menu_entry_coordinates_variant(NODE_BODY(node));
}
