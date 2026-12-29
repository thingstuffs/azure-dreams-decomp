#include "common.h"
#include "town/shop/item.h"

/* Re-enable the primary item menu once the selected display is scheduled for release. */
void set_item_menu_record_active(ItemMenuObjectNode *menu_node) {
    menu_node->menu.enabled = 1;
}
