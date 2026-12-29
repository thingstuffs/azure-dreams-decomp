#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Restore the handlers of catalog parts 14 to 27 and clear their Y rotation. */
void bind_catalog_detail_parts_facing_front(void) {
    s32 i = 0;
    ItemMenuPart **slots = catalog_display_node_slots;

    slots += CATALOG_SECONDARY_BASE;
    for (; i < 14; i++) {
        slots[i]->handler = catalog_initial_handlers[i].handler;
        slots[i]->vector->position.rotation_y = 0;
    }
}
