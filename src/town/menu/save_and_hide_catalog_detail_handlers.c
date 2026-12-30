#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/item_view/name_entry_menu.h"
#include "town/data.h"

#include "town/menu/catalog_parts.h"

/* Save and clear the handlers for catalog detail slots 16 through 27. */
void save_and_hide_catalog_detail_handlers(struct CatalogDisplay *unused_display) {
    s32 i = CATALOG_SECONDARY_CONTENT;
    void **backup = catalog_handler_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + CATALOG_SECONDARY_CONTENT;

    for (; i < CATALOG_GRID_BASE; i++, slot++, backup++) {
        *backup = (*slot)->handler;
        (*slot)->handler = NULL;
    }
}
