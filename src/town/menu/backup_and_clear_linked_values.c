#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/data.h"

#include "town/menu/catalog_parts.h"

/* Save and clear the values referenced by slots sixteen through twenty-seven. */
void backup_and_clear_linked_values(struct CatalogDisplay *unused_display) {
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
        value_index += 1;
        *backup_value = (*value_slot)->handler;
        value_ptr = *value_slot;
        value_slot += 1;
        value_ptr->handler = 0;
        backup_value += 1;
    } while (value_index < 0x1C);
}
