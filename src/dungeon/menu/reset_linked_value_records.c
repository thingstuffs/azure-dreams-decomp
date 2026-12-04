#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Copy 14 initial values into the referenced records and clear their linked counters. */
void reset_linked_value_records(void) {
    CatalogInitialHandler *initial_values;
    void *initial_value;
    ItemMenuPart *record_value;
    s32 record_index;
    ItemMenuPart **table_base;
    ItemMenuPart **record_slot;

    record_index = 0;
    table_base = catalog_display_node_slots;
    record_slot = table_base + 14;
    initial_values = menu_initial_value_pairs;
    do {
        record_value = *record_slot;
        initial_value = initial_values->handler;
        initial_values++;
        record_value->handler = initial_value;
        record_index += 1;
        ((CatalogDisplayVector *)(*record_slot)->vector)->unsigned_halves.unk_02 = 0;
        record_slot++;
    } while (record_index < 0xE);
}
