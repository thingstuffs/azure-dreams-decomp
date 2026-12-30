#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/item_view/name_entry_menu.h"
#include "town/data.h"
#include "town/menu/catalog_parts.h"

/* Restore saved values to the entries in slots sixteen through twenty-seven. */
void restore_catalog_detail_handlers(struct CatalogDisplay *unused_display) {
    s32 i = CATALOG_SECONDARY_CONTENT;
    void **backup = catalog_handler_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + CATALOG_SECONDARY_CONTENT;

    for (; i < CATALOG_GRID_BASE; slot++, i++, backup++) {
        (*slot)->handler = *backup;
    }
}
