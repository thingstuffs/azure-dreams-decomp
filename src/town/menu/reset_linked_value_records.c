#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize fourteen entries from the value table and clear their linked counters. */
void reset_linked_value_records(void) {
    s32 i = 0;
    ItemMenuPart **slots = catalog_display_node_slots;

    slots += 14;
    for (; i < 14; i++) {
        slots[i]->handler = menu_initial_value_pairs[i].handler;
        slots[i]->vector->position.rotation_y = 0;
    }
}
