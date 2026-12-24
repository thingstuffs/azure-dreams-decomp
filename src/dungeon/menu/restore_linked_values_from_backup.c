#include "common.h"
#include "shared/menu_values.h"
#include "dungeon/menu/entries.h"
#include "dungeon/data.h"
#include "town/menu/catalog_parts.h"

/* Restore 12 referenced values from the backup array. */
void restore_linked_values_from_backup(struct CatalogDisplay *unused_display) {
    s32 i = 16;
    void **backup = menu_value_backup;
    ItemMenuPart **slots = catalog_display_node_slots;
    ItemMenuPart **slot = slots + 16;

    for (; i < 28; slot++, i++, backup++) {
        (*slot)->handler = *backup;
    }
}
