#include "common.h"
#include "slus.h"
#include "town/scene/flags.h"
#include "town/menu.h"
#include "town/data.h"

#include "town/menu/catalog_glyph_data.h"

/* Initializes the entry list with cleared states and values spaced by 48. */
void initialize_catalog_glyph_cache(void) {
    s16 entry_index;

    catalog_lookup_count = 0;
    catalog_cache_head = catalog_cache_nodes;
    for (entry_index = 0; entry_index < CATALOG_GLYPH_NODE_COUNT; entry_index++) {
        if (entry_index != CATALOG_GLYPH_NODE_COUNT - 1) {
            catalog_cache_nodes[entry_index].next = &catalog_cache_nodes[entry_index + 1];
        } else {
            catalog_cache_nodes[entry_index].next = 0;
        }
        catalog_cache_nodes[entry_index].pixel_offset = entry_index * 48;
        catalog_cache_nodes[entry_index].char_code = 0;
    }
    append_frame_callback(reset_catalog_lookup_count);
}
