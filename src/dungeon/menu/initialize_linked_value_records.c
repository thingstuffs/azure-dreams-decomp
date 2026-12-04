#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize 14 entries from the value table and set each linked field to 0x800. */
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
        ((CatalogDisplayVector *)(*entry_slot)->vector)->unsigned_halves.unk_02 = initial_value;
        entry_slot++;
    } while (entry_index < 0xE);
}
