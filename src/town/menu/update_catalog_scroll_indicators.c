#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog.h"
#include "town/menu.h"


#include "town/menu/catalog_scroll_data.h"

/* Show the scroll indicators the direction mask asks for; when they are switched off, clear them and parts 26 and
 * 27. */
void update_catalog_scroll_indicators(CatalogDisplay *display)
{
    if (display->scroll_indicator_visible != 0) {
        if (display->scroll_direction_mask & 1) {
            catalog_display_node_slots[12]->handler = catalog_scroll_up_indicator_commands;
        }
        if (display->scroll_direction_mask & 2) {
            catalog_display_node_slots[13]->handler = catalog_scroll_down_indicator_commands;
            return;
        }
    } else {
        ItemMenuPart **state = catalog_display_node_slots;

        state[12]->handler = 0;
        state[13]->handler = 0;
        state[26]->handler = 0;
        state[27]->handler = 0;
    }
}
