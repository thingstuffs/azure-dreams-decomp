#include "common.h"
#include "shared/menu_values.h"
#include "dungeon/menu/entries.h"
#include "dungeon/data.h"
#include "town/menu/catalog_parts.h"



/* Save 12 referenced values to the backup array and clear the originals. */
void backup_and_clear_linked_values(struct CatalogDisplay *unused_display) {
    s32 i = 16;
    void **backup = menu_value_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + 16;

    for (; i < 28; i++, slot++, backup++) {
        *backup = (*slot)->handler;
        (*slot)->handler = 0;
    }
}
