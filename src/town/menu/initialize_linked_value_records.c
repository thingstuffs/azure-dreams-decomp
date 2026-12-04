#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize 14 entries from alternating source values and set their linked halfwords to 0x800. */
void initialize_linked_value_records(void) {
    s32 entry_index;
    CatalogInitialHandler *source_values;
    ItemMenuPart **entry_slot;
    ItemMenuPart **entry_table;
    s16 initial_value;

    entry_index = 0;
    initial_value = 0x800;
    entry_table = catalog_display_node_slots;
    entry_slot = entry_table + 14;
    source_values = menu_initial_value_pairs;
    do {
        (*entry_slot)->handler = source_values->handler;
        source_values++;
        entry_index++;
        ((CatalogDisplayVector *)(*entry_slot)->vector)->unsigned_halves.unk_02 = initial_value;
        entry_slot++;
    } while (entry_index < 14);
}
