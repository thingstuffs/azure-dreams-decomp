#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog_glyph_data.h"
#include "town/menu.h"
#include "town/data.h"

#include "town/menu/catalog_scroll_data.h"

/* Redraws the previous entry's detail, copies the scroll offset, picks its page handler and places part 22 by its
 * detail value. */
void refresh_catalog_secondary_detail(CatalogDisplay *display)
{
    draw_catalog_secondary_detail(display);
    catalog_secondary_scroll_offset[0] = catalog_scroll_offset;

    if (display->previous_entry == CATALOG_LAST_PAGE_RIGHT) {
        display->parts[21]->handler = catalog_detail_fallback;
    } else {
        u32 previous_entry = display->previous_entry;
        display->parts[21]->handler = catalog_detail_pages[previous_entry >> CATALOG_PAGE_SHIFT];
    }

    catalog_display_node_slots[22]->position->x =
        (((5 - catalog_glyphs[display->previous_entry].detail_x_steps) * 6) + 0xD2);
}
