#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog_glyph_data.h"
#include "town/menu.h"
#include "town/data.h"

#include "town/menu/catalog_scroll_data.h"

/* Select the town object's image and update its sprite field from the image entry. */
void refresh_catalog_secondary_detail(CatalogDisplay *town_obj)
{
    draw_catalog_secondary_detail(town_obj);
    catalog_secondary_scroll_offset[0] = catalog_scroll_offset;

    if (town_obj->previous_entry == 0x31) {
        town_obj->parts->entries[21]->handler = catalog_detail_fallback;
    } else {
        u32 t = town_obj->previous_entry;
        town_obj->parts->entries[21]->handler = catalog_detail_pages[t >> 4];
    }

    catalog_display_node_slots[22]->position->x =
        (((5 - catalog_glyphs[town_obj->previous_entry].detail_value) * 6) + 0xD2);
}
