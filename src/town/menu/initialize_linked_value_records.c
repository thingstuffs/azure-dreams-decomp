#include "common.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize 14 entries from alternating source values and set their linked halfwords to 0x800. */
void initialize_linked_value_records(void) {
    ItemMenuPart **entry_table;
    CatalogInitialHandler *source_record;
    void *source_value;
    ItemMenuPart *entry_value;
    s32 entry_index;
    s32 initial_value;
    ItemMenuPart **entry_slot;

    entry_index = 0;
    initial_value = 0x800;
    entry_table = catalog_display_node_slots;
    entry_slot = entry_table + 14;
    source_record = menu_initial_value_pairs;
    do {
        entry_value = *entry_slot;
        source_value = source_record->handler;
        source_record++;
        entry_value->handler = source_value;
        entry_index += 1;
        (*entry_slot)->vector->position.rotation_y = initial_value;
        entry_slot++;
    } while (entry_index < 0xE);
}
