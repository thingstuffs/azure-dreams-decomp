#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/data.h"

#include "town/menu/catalog_parts.h"

/* Save and clear the values referenced by slots sixteen through twenty-seven. */
void save_and_hide_catalog_detail_handlers(struct CatalogDisplay *unused_display) {
    s32 i = 16;
    void **backup = catalog_handler_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + 16;

    for (; i < 28; i++, slot++, backup++) {
        *backup = (*slot)->handler;
        (*slot)->handler = 0;
    }
}
