#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "town/data.h"

#include "town/menu/catalog_parts.h"

/* Save and clear the values referenced by slots sixteen through twenty-seven. */
void backup_and_clear_linked_values(void) {
    ItemMenuPart **entry_table;
    ItemMenuPart **entry_slot;
    ItemMenuPart *entry;
    void **saved_value;
    s32 slot_index;

    slot_index = 0x10;
    saved_value = menu_value_backup;
    entry_table = catalog_display_node_slots;
    entry_slot = entry_table + 0x10;
    do {
        slot_index += 1;
        *saved_value = (*entry_slot)->handler;
        entry = *entry_slot;
        entry_slot += 1;
        entry->handler = 0;
        saved_value += 1;
    } while (slot_index < 0x1C);
}
