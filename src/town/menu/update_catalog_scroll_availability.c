#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/catalog_detail_data.h"
#include "town/menu/catalog_scroll_data.h"

/* Enable upward scrolling for a nonzero offset and downward scrolling while more text remains below the three
 * visible lines. */
void update_catalog_scroll_availability(CatalogDisplay *display) {
    unsigned char flags;

    if (catalog_scroll_offset != 0) {
        display->scroll_direction_mask |= CATALOG_CAN_SCROLL_UP;
    } else {
        display->scroll_direction_mask &= ~CATALOG_CAN_SCROLL_UP;
    }
    if (catalog_scroll_offset < ((catalog_detail_texts[display->selected_entry].count - CATALOG_VISIBLE_LINES) << 4)) {
        flags = display->scroll_direction_mask | CATALOG_CAN_SCROLL_DOWN;
    } else {
        flags = display->scroll_direction_mask & ~CATALOG_CAN_SCROLL_DOWN;
    }
    display->scroll_direction_mask = flags;
}
