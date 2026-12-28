#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/data.h"
#include "town/menu/catalog_parts.h"

/* Restore saved values to the entries in slots sixteen through twenty-seven. */
void restore_catalog_detail_handlers(struct CatalogDisplay *unused_display) {
    s32 i = 16;
    void **backup = catalog_handler_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + 16;

    for (; i < 28; slot++, i++, backup++) {
        (*slot)->handler = *backup;
    }
}
