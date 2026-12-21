#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/data.h"
#include "town/menu/catalog_parts.h"

/* Restore saved values to the entries in slots sixteen through twenty-seven. */
void restore_linked_values_from_backup(struct CatalogDisplay *unused_display) {
    ItemMenuPart **table_base;
    ItemMenuPart **value_slot;
    ItemMenuPart *value_ptr;
    void **backup_value;
    s32 value_index;

    value_index = 0x10;
    backup_value = menu_value_backup;
    table_base = catalog_display_node_slots;
    value_slot = table_base + 16;
    do {
        value_ptr = *value_slot;
        value_slot++;
        value_index++;
        value_ptr->handler = *backup_value;
        backup_value++;
    } while (value_index < 0x1C);
}
