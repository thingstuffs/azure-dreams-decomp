#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog.h"

/* Restart the visible blink phase, clear the scroll directions and remove both panels' arrow handlers. */
void reset_catalog_scroll_indicators(CatalogDisplay *controller) {
    ItemMenuPart **node_slots = catalog_display_node_slots;

    controller->scroll_indicator_visible = 1;
    controller->scroll_blink_timer = 0;
    controller->scroll_direction_mask = CATALOG_SCROLL_NONE;
    node_slots[12]->handler = NULL;
    node_slots[13]->handler = NULL;
    node_slots[26]->handler = NULL;
    node_slots[27]->handler = NULL;
}
