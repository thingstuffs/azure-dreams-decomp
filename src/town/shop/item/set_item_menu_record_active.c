#include "common.h"
#include "town/shop/item.h"

/* Re-enable the primary item menu after closing its selected display. */
void set_item_menu_record_active(ItemMenuObjectNode *menu_node) {
    menu_node->menu.enabled = 1;
}
