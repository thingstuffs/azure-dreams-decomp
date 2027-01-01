#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog_glyph_data.h"
#include "town/menu.h"
#include "town/data.h"

#include "town/menu/catalog_scroll_data.h"
#include "town/menu/catalog_grid_data.h"

/* Redraw the main detail for the selected entry, reset scrolling, choose its page graphic (entry 50, at index 49, has its own) and
 * place one part by its detail value. */
void refresh_catalog_primary_detail(CatalogDisplay *obj) {
    draw_catalog_primary_detail(obj);
    catalog_scroll_offset = 0;

    if (obj->selected_entry == CATALOG_LAST_PAGE_RIGHT) {
        obj->parts[7]->handler = catalog_detail_fallback;
    } else {
        obj->parts[7]->handler = catalog_detail_pages[obj->selected_entry / CATALOG_PAGE_ENTRIES];
    }

    catalog_display_node_slots[8]->position->x = (5 - catalog_glyphs[obj->selected_entry].detail_x_steps) * 6 + 210;
}
