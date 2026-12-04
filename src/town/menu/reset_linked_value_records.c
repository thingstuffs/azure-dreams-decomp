#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize fourteen entries from the value table and clear their linked counters. */
void reset_linked_value_records(void) {
    ItemMenuPart **entry_slot;
    ItemMenuPart *entry;
    void *initial_value;
    CatalogInitialHandler *value_pair;
    s32 entry_index;
    ItemMenuPart **state_base;

    entry_index = 0;
    state_base = catalog_display_node_slots;
    entry_slot = state_base + 14;
    value_pair = menu_initial_value_pairs;
    do {
        entry = *entry_slot;
        initial_value = value_pair->handler;
        value_pair++;
        entry->handler = initial_value;
        entry_index += 1;
        ((CatalogDisplayVector *)(*entry_slot)->vector)->unsigned_halves.unk_02 = 0;
        entry_slot += 1;
    } while (entry_index < 0xE);
}
