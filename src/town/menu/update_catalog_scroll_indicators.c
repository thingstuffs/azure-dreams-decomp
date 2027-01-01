#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog.h"
#include "town/menu.h"

#include "town/menu/catalog_scroll_data.h"

/* Show the scroll indicators the direction mask asks for; when they are switched off, clear them and parts 26 and
 * 27. */
void update_catalog_scroll_indicators(CatalogDisplay *display) {
    if (display->scroll_indicator_visible != 0) {
        if (display->scroll_direction_mask & CATALOG_CAN_SCROLL_UP) {
            catalog_display_node_slots[12]->handler = catalog_scroll_up_indicator_commands;
        }
        if (display->scroll_direction_mask & CATALOG_CAN_SCROLL_DOWN) {
            catalog_display_node_slots[13]->handler = catalog_scroll_down_indicator_commands;
            return;
        }
    } else {
        ItemMenuPart **node_slots = catalog_display_node_slots;

        node_slots[12]->handler = NULL;
        node_slots[13]->handler = NULL;
        node_slots[26]->handler = NULL;
        node_slots[27]->handler = NULL;
    }
}
