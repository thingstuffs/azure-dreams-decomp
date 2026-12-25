#include "common.h"
#include "town/menu.h"
#include "dungeon/menu/entries.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Initialize 14 entries from alternating source values and set their linked halfwords to 0x800. */
void initialize_linked_value_records(void) {
    s32 i = 0;
    s32 rotation_y = ANGLE_HALF_TURN;
    ItemMenuPart **slots = catalog_display_node_slots;

    slots += 14;
    for (; i < 14; i++) {
        slots[i]->handler = menu_initial_value_pairs[i].handler;
        slots[i]->vector->position.rotation_y = rotation_y;
    }
}
