#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/catalog_detail_data.h"
#include "town/menu/catalog_scroll_data.h"

/* Mark which ways the catalog detail can scroll: up once it is scrolled, down while images remain below a window of
 * three. */
void update_catalog_scroll_availability(CatalogDisplay *display)
{
    unsigned char flags;

    if (catalog_scroll_offset != 0) {
        display->scroll_direction_mask |= 1;
    } else {
        display->scroll_direction_mask &= 0xFE;
    }
    if (catalog_scroll_offset < ((catalog_detail_texts[display->selected_entry].count - 3) << 4)) {
        flags = display->scroll_direction_mask | 2;
    } else {
        flags = display->scroll_direction_mask & 0xFD;
    }
    display->scroll_direction_mask = flags;
}
